/**
 * @file doc/blog_queries.cpp
 * @brief 博客（文档）数据库查询实现
 */

#include "doc/blog_queries.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <utility>

#include <spdlog/spdlog.h>

#include "config/config.h"

namespace
{
    /**
     * @brief 判断字符串是否为合法的 YYYY-MM-DD 日期。
     * @param date 待校验的日期字符串。
     * @return 合法返回 true，否则返回 false。
     */
    auto is_valid_date(const std::string& date) -> bool
    {
        std::tm parsed{};
        std::istringstream ss{ date };
        ss >> std::get_time(&parsed, "%Y-%m-%d");
        if (ss.fail())
            return false;
        std::ostringstream os;
        os << std::put_time(&parsed, "%Y-%m-%d");
        return os.str() == date;
    }

    /**
     * @brief 将 int vector 转换为 PostgreSQL 数组字面量 "{1,2,3}"
     */
    auto join_ids(const std::vector<int>& ids) -> std::string
    {
        std::ostringstream oss;
        oss << "{";
        for (std::size_t i{ 0 }; i < ids.size(); ++i)
        {
            if (i > 0)
                oss << ",";
            oss << ids[i];
        }
        oss << "}";
        return oss.str();
    }

    /**
     * @brief 博客筛选条件（WHERE 片段 + 绑定参数）。
     */
    struct BlogFilter
    {
        std::string  where;       ///< 形如 "WHERE ... AND ..."；无筛选时为空串
        pqxx::params params;      ///< 与占位符顺序一致的查询参数
        int          param_count; ///< 占位符个数，供 LIMIT / OFFSET 继续编号
    };

    /**
     * @brief 构建博客筛选 SQL 片段。
     *
     * 分类 / 标签筛选与关键词搜索的 WHERE 条件集中在此，
     * 供列表查询与计数查询复用，保证两者筛选口径一致。
     *
     * @param query 博客查询参数（page / page_size 不参与筛选）。
     * @return WHERE 片段与对应参数。
     */
    auto build_blog_filter(const doc::BlogQuery& query) -> BlogFilter
    {
        BlogFilter filter{ "", pqxx::params{}, 0 };
        std::ostringstream sql;
        bool has_where{ false };
        int  param_idx{ 0 };

        // 分类筛选（多选取并集）
        if (!query.category_ids.empty())
        {
            sql << "WHERE b.id IN (SELECT blog_id FROM blog_categories_relations "
                << "WHERE category_id = ANY($" << ++param_idx << "::int[])) ";
            filter.params.append("{" + join_ids(query.category_ids) + "}");
            has_where = true;
        }

        // 标签筛选（多选取并集）
        if (!query.tag_ids.empty())
        {
            sql << (has_where ? "AND " : "WHERE ")
                << "b.id IN (SELECT blog_id FROM blog_tag_relations "
                << "WHERE tag_id = ANY($" << ++param_idx << "::int[])) ";
            filter.params.append("{" + join_ids(query.tag_ids) + "}");
            has_where = true;
        }

        // 搜索（标题、描述、分类名、标签名）
        // 使用 ILIKE 进行大小写不敏感模糊匹配
        if (query.search && !query.search->empty())
        {
            spdlog::debug("博客搜索关键词：{}", *query.search);
            sql << (has_where ? "AND " : "WHERE ")
                << "(b.title ILIKE $" << ++param_idx
                << " OR b.description ILIKE $" << param_idx
                << " OR b.id IN ("
                << "SELECT bc.blog_id FROM blog_categories_relations bc "
                << "JOIN blog_categories c ON c.id = bc.category_id "
                << "WHERE c.name ILIKE $" << param_idx
                << ") OR b.id IN ("
                << "SELECT bt.blog_id FROM blog_tag_relations bt "
                << "JOIN blog_tags t ON t.id = bt.tag_id "
                << "WHERE t.name ILIKE $" << param_idx
                << ")) ";
            filter.params.append("%" + *query.search + "%");
        }

        filter.where       = sql.str();
        filter.param_count = param_idx;
        return filter;
    }

    /**
     * @brief 将博客标题编码为可安全用作文件名的字干。
     * @details 保留普通字节，仅对 `%`、`/`、`\` 与控制字符做百分号编码。
     * @param title 博客标题。
     * @return 编码后的文件名字干。
     */
    auto encode_file_stem(std::string_view title) -> std::string
    {
        constexpr char HEX[] = "0123456789ABCDEF";
        std::string out;
        out.reserve(title.size());
        for (const unsigned char c : title)
        {
            if (c < 0x20 || c == 0x7F || c == '%' || c == '/' || c == '\\')
            {
                out.push_back('%');
                out.push_back(HEX[c >> 4]);
                out.push_back(HEX[c & 0x0F]);
            }
            else
            {
                out.push_back(static_cast<char>(c));
            }
        }
        return out;
    }

    /**
     * @brief 将字符串写成 YAML 双引号标量。
     * @param value 待写入的字符串。
     * @return 带双引号并完成转义的 YAML 标量。
     */
    auto yaml_quote(std::string_view value) -> std::string
    {
        constexpr char HEX[] = "0123456789ABCDEF";
        std::string out;
        out.reserve(value.size() + 2);
        out.push_back('"');
        for (const unsigned char c : value)
        {
            switch (c)
            {
            case '\\':
                out += "\\\\";
                break;
            case '"':
                out += "\\\"";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (c < 0x20 || c == 0x7F)
                {
                    out += "\\x";
                    out.push_back(HEX[c >> 4]);
                    out.push_back(HEX[c & 0x0F]);
                }
                else
                {
                    out.push_back(static_cast<char>(c));
                }
            }
        }
        out.push_back('"');
        return out;
    }

    /**
     * @brief 校验博客标题能否作为 .md 文件名。
     * @param title 博客标题。
     * @return std::nullopt 表示成功；否则返回错误消息。
     */
    static auto validate_title(std::string_view title) -> std::optional<std::string>
    {
        if (title.empty())
            return "标题不能为空";
        // 编码后的文件名加上 .md 后缀不得超过文件系统的 255 字节上限
        if (encode_file_stem(title).size() + 3 > 255)
            return "标题过长（作为文件名最多 252 字节）";
        return std::nullopt;
    }

    /**
     * @brief 按博客 ID 查找博客标题。
     * @param txn 当前事务。
     * @param id  博客 ID。
     * @return 查找成功返回博客标题；否则返回 std::nullopt。
     */
    auto get_blog_title(pqxx::work& txn, int id) -> std::optional<std::string>
    {
        const auto row = txn.exec(
            "SELECT title FROM blogs WHERE id = $1",
            pqxx::params{ id }
        );
        if (row.empty())
            return std::nullopt;
        return row[0]["title"].as<std::string>();
    }

    /**
     * @brief 查询博客关联的全部标签 ID。
     * @param txn     当前事务。
     * @param blog_id 博客 ID。
     * @return 标签 ID 列表。
     */
    auto get_blog_tag_ids(pqxx::work& txn, int blog_id) -> std::vector<int>
    {
        const auto rows = txn.exec(
            "SELECT tag_id FROM blog_tag_relations WHERE blog_id = $1",
            pqxx::params{ blog_id }
        );

        std::vector<int> ids;
        ids.reserve(rows.size());
        for (const auto& row : rows)
        {
            ids.push_back(row["tag_id"].as<int>());
        }
        return ids;
    }

    /**
     * @brief 查询博客关联的全部分类 ID。
     * @param txn     当前事务。
     * @param blog_id 博客 ID。
     * @return 分类 ID 列表。
     */
    auto get_blog_category_ids(pqxx::work& txn, int blog_id) -> std::vector<int>
    {
        const auto rows = txn.exec(
            "SELECT category_id FROM blog_categories_relations WHERE blog_id = $1",
            pqxx::params{ blog_id }
        );

        std::vector<int> ids;
        ids.reserve(rows.size());
        for (const auto& row : rows)
        {
            ids.push_back(row["category_id"].as<int>());
        }
        return ids;
    }

    /**
     * @brief 刷新指定分类与标签的博客计数。
     * @details 分类 / 标签的 count 即“属于该分类 / 使用该标签的博客数”
     *          在博客关联发生变化后调用：按实际关联重算而非手动修改，确保正确性。
     * @param txn          当前事务。
     * @param category_ids 需要重算的分类 ID 列表。
     * @param tag_ids      需要重算的标签 ID 列表。
     */
    void refresh_category_tag_counts(
        pqxx::work&             txn,
        const std::vector<int>& category_ids,
        const std::vector<int>& tag_ids)
    {
        if (!category_ids.empty())
        {
            txn.exec(
                "UPDATE blog_categories c SET count = ("
                "SELECT COUNT(*) FROM blog_categories_relations r WHERE r.category_id = c.id) "
                "WHERE c.id = ANY($1::int[])",
                pqxx::params{ "{" + join_ids(category_ids) + "}" }
            );
        }

        if (!tag_ids.empty())
        {
            txn.exec(
                "UPDATE blog_tags t SET count = ("
                "SELECT COUNT(*) FROM blog_tag_relations r WHERE r.tag_id = t.id) "
                "WHERE t.id = ANY($1::int[])",
                pqxx::params{ "{" + join_ids(tag_ids) + "}" }
            );
        }
    }

    /**
     * @brief 批量维护分类-标签关联计数。
     * @details 先确保关联行存在（缺失时以 0 插入），再按 delta 增减计数。
     * @param txn    当前事务。
     * @param pairs  (分类 ID, 标签 ID) 组合列表。
     * @param delta  计数增量（+1 / -1）。
     */
    void apply_category_tag_deltas(
        pqxx::work&                             txn,
        const std::vector<std::pair<int, int>>& pairs,
        int                                     delta)
    {
        for (const auto& [category_id, tag_id] : pairs)
        {
            txn.exec(
                "INSERT INTO category_tag_relations (category_id, tag_id, count) "
                "VALUES ($1, $2, 0) ON CONFLICT DO NOTHING",
                pqxx::params{ category_id, tag_id }
            );
            txn.exec(
                "UPDATE category_tag_relations SET count = count + $3 "
                "WHERE category_id = $1 AND tag_id = $2",
                pqxx::params{ category_id, tag_id, delta }
            );
        }
    }

    /**
     * @brief 由分类 ID 列表与标签 ID 列表拼出全部 (分类, 标签) 组合。
     * @details 用双重循环直接拼出所有分类 ID 和标签 ID 的组合对。
     * @param category_ids 分类 ID 列表。
     * @param tag_ids      标签 ID 列表。
     * @return (分类 ID, 标签 ID) 组合列表。
     */
    auto make_category_tag_pairs(
        const std::vector<int>& category_ids,
        const std::vector<int>& tag_ids)
    -> std::vector<std::pair<int, int>>
    {
        std::vector<std::pair<int, int>> pairs;
        pairs.reserve(category_ids.size() * tag_ids.size());

        for (const int category_id : category_ids)
        {
            for (const int tag_id : tag_ids)
            {
                pairs.emplace_back(category_id, tag_id);
            }
        }
        return pairs;
    }

    /**
     * @brief 维护“博客新增归属”带来的分类-标签计数（+1）。
     * @details 由传入的分类 / 标签 ID 双重循环拼出组合，每个组合累加 1。
     * @param txn          当前事务。
     * @param category_ids 该博客的分类 ID 列表。
     * @param tag_ids      该博客的标签 ID 列表。
     */
    void add_blog_category_tag_counts(
        pqxx::work&             txn,
        const std::vector<int>& category_ids,
        const std::vector<int>& tag_ids)
    {
        apply_category_tag_deltas(txn, make_category_tag_pairs(category_ids, tag_ids), 1);
    }

    /**
     * @brief 维护“博客移除归属”带来的分类-标签计数（-1）。
     * @details 由传入的分类 / 标签 ID 双重循环拼出组合，每个组合累减 1。
     * @param txn          当前事务。
     * @param category_ids 该博客此前的分类 ID 列表。
     * @param tag_ids      该博客此前的标签 ID 列表。
     */
    void remove_category_tag_counts(
        pqxx::work&             txn,
        const std::vector<int>& category_ids,
        const std::vector<int>& tag_ids)
    {
        apply_category_tag_deltas(txn, make_category_tag_pairs(category_ids, tag_ids), -1);
    }

    /**
     * @brief 用数据库行填充博客列表项。
     * @param item 待填充的博客列表项。
     * @param row  查询结果行。
     */
    void fill_blog_item(doc::BlogItem& item, const pqxx::row_ref& row)
    {
        item.id          = row["id"]         .as<int>();
        item.title       = row["title"]      .as<std::string>();
        item.update_time = row["update_time"].as<std::string>();

        if (!row["description"].is_null())
            item.description = row["description"].as<std::string>();

        if (!row["content"].is_null())
            item.content = row["content"].as<std::string>();
    }

    /**
     * @brief 批量把标签名挂到对应博客列表项上。
     * @details 按 blog_id 建索引后再拼接，避免逐行线性查找。
     * @param txn      当前事务。
     * @param blog_ids 博客 ID 列表；为空时不查询。
     * @param items    待填充的博客列表项。
     */
    void attach_tag_names(
        pqxx::work&                 txn,
        const std::vector<int>&     blog_ids,
        std::vector<doc::BlogItem>& items)
    {
        if (blog_ids.empty())
            return;

        std::unordered_map<int, std::size_t> index;
        index.reserve(items.size());
        for (std::size_t i{ 0 }; i < items.size(); ++i)
        {
            index[items[i].id] = i;
        }

        const auto rows = txn.exec(
            "SELECT bt.blog_id, t.name "
            "FROM blog_tag_relations bt "
            "JOIN blog_tags t ON t.id = bt.tag_id "
            "WHERE bt.blog_id = ANY($1) "
            "ORDER BY t.name",
            pqxx::params{ "{" + join_ids(blog_ids) + "}" }
        );

        for (const auto& row : rows)
        {
            const auto it = index.find(row["blog_id"].as<int>());
            if (it != index.end())
                items[it->second].tags.push_back(row["name"].as<std::string>());
        }
    }

    /**
     * @brief 批量把分类名挂到对应博客列表项上。
     * @details 按 blog_id 建索引后再拼接，避免逐行线性查找。
     * @param txn      当前事务。
     * @param blog_ids 博客 ID 列表；为空时不查询。
     * @param items    待填充的博客列表项。
     */
    void attach_category_names(
        pqxx::work&                 txn,
        const std::vector<int>&     blog_ids,
        std::vector<doc::BlogItem>& items)
    {
        if (blog_ids.empty())
            return;

        std::unordered_map<int, std::size_t> index;
        index.reserve(items.size());
        for (std::size_t i{ 0 }; i < items.size(); ++i)
        {
            index[items[i].id] = i;
        }

        const auto rows = txn.exec(
            "SELECT bc.blog_id, c.name "
            "FROM blog_categories_relations bc "
            "JOIN blog_categories c ON c.id = bc.category_id "
            "WHERE bc.blog_id = ANY($1) "
            "ORDER BY c.name",
            pqxx::params{ "{" + join_ids(blog_ids) + "}" }
        );

        for (const auto& row : rows)
        {
            const auto it = index.find(row["blog_id"].as<int>());
            if (it != index.end())
                items[it->second].categories.push_back(row["name"].as<std::string>());
        }
    }

    /**
     * @brief 检查博客标题是否已被占用（标题同时作为存储文件名）。
     * @param txn        当前事务。
     * @param title      博客标题。
     * @param exclude_id 需要排除的博客 ID（更新时排除自身）。
     * @return true 表示已占用。
     */
    auto is_title_taken(pqxx::work& txn, std::string_view title, int exclude_id) -> bool
    {
        const auto r = txn.exec(
            "SELECT 1 FROM blogs WHERE title = $1 AND id <> $2",
            pqxx::params{ std::string{ title }, exclude_id }
        );
        return !r.empty();
    }

    /**
     * @brief 创建分类；已存在时不插入。
     * @param txn  当前事务。
     * @param name 分类名。
     * @return 新分类 ID；已存在时返回 std::nullopt。
     */
    auto create_category(pqxx::work& txn, std::string_view name) -> std::optional<int>
    {
        const auto r = txn.exec(
            "INSERT INTO blog_categories (name) VALUES ($1) "
            "ON CONFLICT (name) DO NOTHING RETURNING id",
            pqxx::params{ std::string{ name } }
        );
        if (r.empty())
            return std::nullopt;
        return r[0]["id"].as<int>();
    }

    /**
     * @brief 按名称查找分类。
     * @param txn  当前事务。
     * @param name 分类名。
     * @return 分类 ID；不存在时返回 std::nullopt。
     */
    auto find_category(pqxx::work& txn, std::string_view name) -> std::optional<int>
    {
        const auto r = txn.exec(
            "SELECT id FROM blog_categories WHERE name = $1",
            pqxx::params{ std::string{ name } }
        );
        if (r.empty())
            return std::nullopt;
        return r[0]["id"].as<int>();
    }

    /**
     * @brief 创建标签；已存在时不插入。
     * @param txn  当前事务。
     * @param name 标签名。
     * @return 新标签 ID；已存在时返回 std::nullopt。
     */
    auto create_tag(pqxx::work& txn, std::string_view name) -> std::optional<int>
    {
        const auto r = txn.exec(
            "INSERT INTO blog_tags (name) VALUES ($1) "
            "ON CONFLICT (name) DO NOTHING RETURNING id",
            pqxx::params{ name }
        );
        if (r.empty())
            return std::nullopt;
        return r[0]["id"].as<int>();
    }

    /**
     * @brief 按名称查找标签。
     * @param txn  当前事务。
     * @param name 标签名。
     * @return 标签 ID；不存在时返回 std::nullopt。
     */
    auto find_tag(pqxx::work& txn, std::string_view name) -> std::optional<int>
    {
        const auto r = txn.exec(
            "SELECT id FROM blog_tags WHERE name = $1",
            pqxx::params{ name }
        );
        if (r.empty())
            return std::nullopt;
        return r[0]["id"].as<int>();
    }

    /**
     * @brief 关联博客与标签。
     * @param txn     当前事务。
     * @param blog_id 博客 ID。
     * @param tag_ids 标签 ID 列表。
     */
    void link_blog_tags(pqxx::work& txn, int blog_id, const std::vector<int>& tag_ids)
    {
        for (int tid : tag_ids)
        {
            txn.exec("INSERT INTO blog_tag_relations (blog_id, tag_id) VALUES ($1, $2) "
                     "ON CONFLICT DO NOTHING",
                     pqxx::params{ blog_id, tid });
        }
    }

    /**
     * @brief 关联博客与分类。
     * @param txn          当前事务。
     * @param blog_id      博客 ID。
     * @param category_ids 分类 ID 列表。
     */
    void link_blog_categories(pqxx::work& txn, int blog_id, const std::vector<int>& category_ids)
    {
        for (int cid : category_ids)
        {
            txn.exec("INSERT INTO blog_categories_relations (blog_id, category_id) VALUES ($1, $2) "
                     "ON CONFLICT DO NOTHING",
                     pqxx::params{ blog_id, cid });
        }
    }

    /**
     * @brief 把分类名解析为分类 ID，不存在的分类随即创建。
     * @param txn   当前事务。
     * @param names 分类名列表。
     * @return 与输入顺序一致的分类 ID 列表；
     *         解析失败返回 std::nullopt。
     */
    auto resolve_category_ids(pqxx::work& txn, const std::vector<std::string>& names)
    -> std::optional<std::vector<int>>
    {
        std::vector<int> ids;
        ids.reserve(names.size());
        for (const auto& name : names)
        {
            auto id = create_category(txn, name);
            if (!id)
                id = find_category(txn, name);
            if (!id)
                return std::nullopt;
            ids.push_back(*id);
        }
        return ids;
    }

    /**
     * @brief 把标签名解析为标签 ID，不存在的标签随即创建。
     * @param txn   当前事务。
     * @param names 标签名列表。
     * @return 与输入顺序一致的标签 ID 列表；
     *         解析失败返回 std::nullopt。
     */
    auto resolve_tag_ids(pqxx::work& txn, const std::vector<std::string>& names)
    -> std::optional<std::vector<int>>
    {
        std::vector<int> ids;
        ids.reserve(names.size());
        for (const auto& name : names)
        {
            auto id = create_tag(txn, name);
            if (!id)
                id = find_tag(txn, name);
            if (!id)
                return std::nullopt;
            ids.push_back(*id);
        }
        return ids;
    }

    /**
     * @brief 生成 Frontmatter 并写入博客 .md 文件。
     * @param blog 博客内容与元信息。
     * @return 任务执行成功返回 std::nullopt；否则返回错误消息。
     */
    auto write_blog_md(const doc::BlogContent& blog)
    -> std::optional<std::string>
    {
        std::ostringstream fm;
        fm << "---\n";
        fm << "title: " << yaml_quote(blog.title) << "\n";
        fm << "description: " << yaml_quote(blog.description) << "\n";
        fm << "categories: [";
        for (std::size_t i{ 0 }; i < blog.categories.size(); ++i)
        {
            if (i > 0)
                fm << ", ";
            fm << yaml_quote(blog.categories[i]);
        }
        fm << "]\n";
        fm << "tags: [";
        for (std::size_t i{ 0 }; i < blog.tags.size(); ++i)
        {
            if (i > 0)
                fm << ", ";
            fm << yaml_quote(blog.tags[i]);
        }
        fm << "]\n";
        fm << "update_time: " << yaml_quote(blog.date) << "\n";
        fm << "---\n\n";
        fm << blog.content;

        const std::filesystem::path out_path{
            std::filesystem::path{ config::config()["FILE_PATH"] } / "blogs"
            / doc::blog_md_file_name(blog.title)
        };
        std::filesystem::create_directories(out_path.parent_path());
        std::ofstream ofs{ out_path, std::ios::binary };
        if (!ofs)
        {
            spdlog::error("保存博客失败：写入文件 {} 失败！", out_path.string());
            return std::string{ "保存博客失败" };
        }
        ofs << fm.str();
        ofs.close();
        return std::nullopt;
    }

    /**
     * @brief 删除博客 .md 文件。
     * @param title 博客标题（同时作为存储文件名）。
     * @return std::nullopt 表示成功；否则返回错误消息。
     */
    auto delete_blog_md(std::string_view title) -> std::optional<std::string>
    {
        std::error_code ec;
        const std::filesystem::path blogs_root{ std::filesystem::path{ config::config()["FILE_PATH"] } / "blogs" };
        const std::filesystem::path md_path{ blogs_root / doc::blog_md_file_name(title) };
        std::filesystem::remove(md_path, ec);
        if (ec)
        {
            spdlog::error("删除博客失败：{} - {}", md_path.string(), ec.message());
            return std::string{ "删除博客失败" };
        }
        return std::nullopt;
    }

} // namespace



namespace doc
{
    auto valid_blog_date(const std::string& update_time) -> std::string
    {
        if (is_valid_date(update_time))
            return update_time;
        return "";
    }

    auto blog_md_file_name(std::string_view title) -> std::string
    {
        return encode_file_stem(title) + ".md";
    }

    auto get_categories(pqxx::connection& conn) -> std::vector<Category>
    {
        spdlog::debug("正在从数据库获取分类列表...");
        pqxx::work txn{ conn };

        // 仅返回 count > 0 的分类。
        const auto rows = txn.exec(
            "SELECT c.id, c.name, c.count FROM blog_categories c "
            "WHERE c.count > 0 "
            "ORDER BY c.id"
        );
        txn.commit();

        std::vector<Category> result;
        result.reserve(rows.size());
        for (const auto& row : rows)
        {
            result.push_back({
                row["id"]   .as<int>(),
                row["name"] .as<std::string>(),
                row["count"].as<int>()
            });
        }
        spdlog::debug("从数据库获取分类列表完成。");
        return result;
    }

    auto get_tags(
        pqxx::connection&       conn,
        const std::vector<int>& category_ids)
    -> std::vector<Tag>
    {
        spdlog::debug("正在从数据库获取标签列表...");
        pqxx::work txn{ conn };

        // 仅返回 count > 0 的标签。
        const std::string sql = category_ids.empty()
                              ? "SELECT t.id, t.name, t.count FROM blog_tags t "
                                "WHERE t.count > 0 "
                                "ORDER BY t.id"
                              : "SELECT t.id, t.name, t.count FROM blog_tags t "
                                "WHERE t.count > 0 AND EXISTS ("
                                "SELECT 1 FROM category_tag_relations ct "
                                "WHERE ct.tag_id = t.id "
                                "AND ct.category_id = ANY($1::int[]) AND ct.count > 0) "
                                "ORDER BY t.id";

        const auto rows = category_ids.empty()
                        ? txn.exec(sql)
                        : txn.exec(sql, pqxx::params{ "{" + join_ids(category_ids) + "}" });
        txn.commit();

        std::vector<Tag> result;
        result.reserve(rows.size());
        for (const auto& row : rows)
        {
            result.push_back({
                row["id"]   .as<int>(),
                row["name"] .as<std::string>(),
                row["count"].as<int>()
            });
        }
        spdlog::debug("从数据库获取标签列表完成。");
        return result;
    }

    auto get_blogs(
        pqxx::connection& conn,
        const BlogQuery&  query)
    -> std::vector<BlogItem>
    {
        spdlog::debug("正在从数据库获取博客列表...");
        pqxx::work txn{ conn };

        auto filter = build_blog_filter(query);

        // 动态构建 SQL
        std::ostringstream sql;
        sql << "SELECT b.id, b.title, b.description, "
               "TO_CHAR(b.update_time, 'YYYY-MM-DD') AS update_time "
               "FROM blogs b "
            << filter.where;

        // 统一排序：更新日期晚的在前；更新日期相同则 id 大的在前
        sql << "ORDER BY b.update_time DESC, b.id DESC";

        // 按需分页：只取当前页的数据（page_size 为 0 时不分页，返回全部）
        if (query.page_size > 0)
        {
            const int page = query.page > 0 ? query.page : 1;
            sql << " LIMIT $" << (filter.param_count + 1)
                << " OFFSET $" << (filter.param_count + 2);
            filter.params.append(query.page_size);
            filter.params.append((page - 1) * query.page_size);
        }

        const auto rows = txn.exec(sql.str(), filter.params);

        // 所有博客的 ID
        std::vector<int> blog_ids;
        blog_ids.reserve(rows.size());

        std::vector<BlogItem> result;
        result.reserve(rows.size());

        for (const auto& row : rows)
        {
            const int id = row["id"].as<int>();
            blog_ids.push_back(id);

            BlogItem item;
            item.id          = id;
            item.title       = row["title"]      .as<std::string>();
            item.update_time = row["update_time"].as<std::string>();
            if (!row["description"].is_null())
                item.description = row["description"].as<std::string>();
            result.push_back(std::move(item));
        }

        // 批量查询标签
        attach_tag_names(txn, blog_ids, result);

        // 批量查询分类
        attach_category_names(txn, blog_ids, result);

        txn.commit();
        spdlog::debug("从数据库获取博客列表完成。");
        return result;
    }

    auto count_blogs(
        pqxx::connection& conn,
        const BlogQuery&  query)
    -> int
    {
        spdlog::debug("正在统计符合条件的博客总数...");
        pqxx::work txn{ conn };

        const auto filter = build_blog_filter(query);

        // 与 get_blogs 相同的 FROM / 筛选条件，保证计数与列表口径一致
        std::ostringstream sql;
        sql << "SELECT COUNT(*) FROM blogs b " << filter.where;

        const auto row = txn.exec(sql.str(), filter.params);

        txn.commit();
        const int total = row[0][0].as<int>();
        spdlog::debug("符合条件的博客总数：{}", total);
        return total;
    }

    auto get_blog_by_id(
        pqxx::connection& conn,
        int               id)
    -> std::optional<BlogItem>
    {
        if (id <= 0)
            return std::nullopt;

        spdlog::debug("正在从数据库按博客 ID 获取博客：{}", id);
        pqxx::work txn{ conn };

        const auto row = txn.exec(
            "SELECT b.id, b.title, b.description, b.content, "
            "TO_CHAR(b.update_time, 'YYYY-MM-DD') AS update_time "
            "FROM blogs b "
            "WHERE b.id = $1",
            pqxx::params{ id }
        );

        if (row.empty())
        {
            spdlog::info("博客不存在：{}", id);
            return std::nullopt;
        }

        BlogItem item{};
        fill_blog_item(item, row[0]);

        // 查询分类与标签（items 拷贝 item，供下方日志继续使用 item.title）
        const std::vector<int> ids{ item.id };
        std::vector<BlogItem>  items{ item };

        attach_category_names(txn, ids, items);
        attach_tag_names(txn, ids, items);
        item = std::move(items.front());

        txn.commit();
        spdlog::debug("博客获取成功：{}", item.title);
        return item;
    }

    auto save_blog(
        pqxx::connection& conn,
        BlogContent&      blog)
    -> std::expected<int, std::string>
    {
        // 校验标题能否作为存储文件名
        if (auto err = validate_title(blog.title))
            return std::unexpected(*err);

        pqxx::work txn{ conn };

        // 标题同时作为存储文件名，不能与其他博客重复
        if (is_title_taken(txn, blog.title, 0))
            return std::unexpected("博客标题已被占用");

        // 解析分类与标签：不存在的随即创建
        const auto category_ids = resolve_category_ids(txn, blog.categories);
        if (!category_ids)
            return std::unexpected("创建分类失败");

        const auto tag_ids = resolve_tag_ids(txn, blog.tags);
        if (!tag_ids)
            return std::unexpected("创建标签失败");

        // 插入博客数据库记录
        std::string dt{ blog.date };

        pqxx::result rows = txn.exec(
            "INSERT INTO blogs (title, description, content, update_time) "
            "VALUES ($1, $2, $3, $4::date) RETURNING id",
            pqxx::params{ blog.title,
                          blog.description,
                          blog.content, dt }
        );
        if (rows.empty())
        {
            spdlog::error("博客信息插入数据库失败。");
            return std::unexpected("创建博客记录失败");
        }

        const auto row = rows[0];
        const int blog_id = row["id"].as<int>();

        // 关联博客与分类、标签
        link_blog_categories(txn, blog_id, *category_ids);
        link_blog_tags(txn, blog_id, *tag_ids);
        // 为该博客的每个 (分类, 标签) 组合累加关联计数
        add_blog_category_tag_counts(txn, *category_ids, *tag_ids);
        // 更新分类 / 标签自身的计数
        refresh_category_tag_counts(txn, *category_ids, *tag_ids);

        txn.commit();

        // 生成 Frontmatter 并写入 .md
        if (auto err = write_blog_md(blog))
            return std::unexpected(*err);

        return blog_id;
    }

    auto delete_blog(
        pqxx::connection& conn,
        int               id)
    -> std::optional<std::string>
    {
        if (id <= 0)
            return "缺少 id 参数";

        pqxx::work txn{ conn };

        // 查找博客记录
        const auto title = get_blog_title(txn, id);
        if (!title)
            return "博客不存在";

        // 记录该博客的分类和标签，用于删除后重新计数
        const auto category_ids = get_blog_category_ids(txn, id);
        const auto tag_ids      = get_blog_tag_ids(txn, id);
        // 删除博客记录（CASCADE 自动清理 blog_categories_relations / blog_tag_relations 关联）
        txn.exec("DELETE FROM blogs WHERE id = $1", pqxx::params{ id });
        // 递减该博客涉及的 (分类, 标签) 关联计数，并重新计算各自计数
        remove_category_tag_counts(txn, category_ids, tag_ids);
        refresh_category_tag_counts(txn, category_ids, tag_ids);

        txn.commit();

        // 删除服务器上的 .md 文件
        if (auto err = delete_blog_md(*title))
            return err;

        return std::nullopt;
    }

    auto update_blog(
        pqxx::connection& conn,
        BlogContent&      blog,
        int               id)
    -> std::optional<std::string>
    {
        // 校验标题能否作为存储文件名
        if (auto err = validate_title(blog.title))
            return err;

        pqxx::work txn{ conn };

        // 取原标题：用于判断是否需要重命名 .md 文件
        const auto old_title = get_blog_title(txn, id);
        if (!old_title)
            return "博客不存在";

        const bool title_changed = (*old_title != blog.title);

        // 更新前记录旧的分类 / 标签，用于递减计数
        const auto old_category_ids = get_blog_category_ids(txn, id);
        const auto old_tag_ids      = get_blog_tag_ids(txn, id);

        // 解析新分类与新标签：不存在的随即创建
        const auto new_category_ids = resolve_category_ids(txn, blog.categories);
        if (!new_category_ids)
        {
            spdlog::error("更新博客失败：解析分类失败。");
            return "创建分类失败";
        }

        const auto new_tag_ids = resolve_tag_ids(txn, blog.tags);
        if (!new_tag_ids)
        {
            spdlog::error("更新博客失败：解析标签失败。");
            return "创建标签失败";
        }

        // 标题变更时检查新标题是否已被占用（标题同时作为存储文件名）
        if (title_changed && is_title_taken(txn, blog.title, id))
        {
            spdlog::error("更新博客失败：新标题 {} 已被占用。", blog.title);
            return "博客标题已被其他博客占用";
        }

        // 更新博客数据库记录
        std::string dt{ blog.date };
        txn.exec(
            "UPDATE blogs SET title = $1, description = $2, content = $3, "
            "update_time = $4::date WHERE id = $5",
            pqxx::params{ blog.title, blog.description,
                          blog.content, dt, id });

        // 重建博客-分类关联（先删后插）
        txn.exec("DELETE FROM blog_categories_relations WHERE blog_id = $1", pqxx::params{ id });
        link_blog_categories(txn, id, *new_category_ids);

        // 重建博客-标签关联（先删后插）
        txn.exec("DELETE FROM blog_tag_relations WHERE blog_id = $1", pqxx::params{ id });
        link_blog_tags(txn, id, *new_tag_ids);

        // 撤下旧组合的计数，再为新组合建立关联并累加计数
        // 分类 / 标签本身不删除：无博客使用时保留在库中，只是不再出现在筛选器里
        remove_category_tag_counts(txn, old_category_ids, old_tag_ids);
        add_blog_category_tag_counts(txn, *new_category_ids, *new_tag_ids);

        // 刷新新旧分类 / 标签的博客计数（新旧 ID 合并后一次重算）
        auto refresh_category_ids = old_category_ids;
        refresh_category_ids.insert(refresh_category_ids.end(), new_category_ids->begin(), new_category_ids->end());

        auto refresh_tag_ids = old_tag_ids;
        refresh_tag_ids.insert(refresh_tag_ids.end(), new_tag_ids->begin(), new_tag_ids->end());

        refresh_category_tag_counts(txn, refresh_category_ids, refresh_tag_ids);

        txn.commit();

        // 如果标题变更，删除旧 .md 文件
        if (title_changed)
        {
            if (auto err = delete_blog_md(*old_title); err)
                return err;
        }

        // 生成 Frontmatter 并写入新 .md 文件
        if (auto err = write_blog_md(blog); err)
            return err;

        spdlog::info("博客更新成功。");
        return std::nullopt;
    }

} // namespace doc
