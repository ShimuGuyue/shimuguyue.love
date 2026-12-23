/**
 * @file doc/blog_queries.h
 * @brief 博客（文档）数据库查询函数
 */
#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>
#include <pqxx/pqxx>

namespace doc
{
    /**
     * @brief 分类信息。
     */
    struct Category
    {
        int         id;
        std::string name;
        int         count;
    };

    /**
     * @brief 标签信息。
     */
    struct Tag
    {
        int         id;
        std::string name;
        int         count;
    };

    /**
     * @brief 博客列表项。
     */
    struct BlogItem
    {
        int                        id;
        std::string                title;
        std::optional<std::string> description;
        std::optional<std::string> content;
        std::string                update_time;
        std::vector<std::string>   categories;
        std::vector<std::string>   tags;
    };

    /**
     * @brief 博客列表查询参数。
     */
    struct BlogQuery
    {
        std::vector<int>           category_ids;
        std::vector<int>           tag_ids;
        std::optional<std::string> search;
        int                        page      = 1; ///< 页码，从 1 开始
        int                        page_size = 0; ///< 每页条数，0 表示不分页（返回全部）
    };

    /**
     * @brief 博客内容与元信息。
     * @details 保存 / 更新博客共用，把标题、描述、分类、标签、正文、
     *          日期与文件相对路径打成一个整体，替代冗长的位置参数列表。
     */
    struct BlogContent
    {
        std::string              title;       ///< 标题（同时作为存储文件名）
        std::string              description; ///< 描述
        std::vector<std::string> categories;  ///< 分类列表
        std::vector<std::string> tags;        ///< 标签列表
        std::string              content;     ///< 博客正文（Markdown）
        std::string              date;        ///< 更新日期（YYYY-MM-DD）
    };

    /**
     * @brief 校验博客更新时间（YYYY-MM-DD）。
     * @param update_time 更新时间（YYYY-MM-DD）。
     * @return 合法时返回原字符串；缺失或格式无效时返回空字符串。
     */
    [[nodiscard]] auto valid_blog_date(const std::string& update_time) -> std::string;

    /**
     * @brief 由博客标题生成存储文件名（含 .md 后缀）。
     * @details 普通标题直接作为文件名；仅对不能安全用于文件名的字符
     *          （`%`、路径分隔符与控制字符）做百分号转义，保证不同标题映射到不同文件名。
     * @param title 博客标题。
     * @return 存储文件名。
     */
    [[nodiscard]] auto blog_md_file_name(std::string_view title) -> std::string;


    /**
     * @brief 查询分类列表。
     * @details 仅返回 count > 0 的分类。
     * @param conn 数据库连接。
     * @return 分类列表。
     */
    [[nodiscard]] auto get_categories(pqxx::connection& conn) -> std::vector<Category>;

    /**
     * @brief 查询标签列表，可按分类过滤。
     * @details 仅返回 count > 0 的标签，可按分类过滤。
     * @param conn         数据库连接。
     * @param category_ids 分类 ID 列表；为空表示不过滤。
     * @return 标签列表。
     */
    [[nodiscard]] auto get_tags(
        pqxx::connection&       conn,
        const std::vector<int>& category_ids)
    -> std::vector<Tag>;

    /**
     * @brief 查询博客列表，支持筛选和搜索。
     * @param conn  数据库连接。
     * @param query 筛选参数。
     * @return 博客列表项。
     */
    [[nodiscard]] auto get_blogs(
        pqxx::connection& conn,
        const BlogQuery&  query)
    -> std::vector<BlogItem>;

    /**
     * @brief 统计符合条件的博客总数（分页用）。
     *
     * 筛选口径与 get_blogs 完全一致（分类 / 标签 / 关键词），
     * 忽略 query.page 与 query.page_size。
     *
     * @param conn  数据库连接。
     * @param query 筛选参数。
     * @return 符合条件的博客总数。
     */
    [[nodiscard]] auto count_blogs(
        pqxx::connection& conn,
        const BlogQuery&  query)
    -> int;

    /**
     * @brief 根据博客 ID 查询单篇博客。
     * @param conn 数据库连接。
     * @param id   博客 ID。
     * @return 成功返回 BlogItem，
     *         失败返回 std::nullopt。
     */
    [[nodiscard]] auto get_blog_by_id(
        pqxx::connection& conn,
        int               id)
     -> std::optional<BlogItem>;

    /**
     * @brief 删除博客及相关元数据，同时删除 .md 文件。
     * @details 删除博客记录,
     *          CASCADE 自动清理 blog_categories_relations / blog_tag_relations 关联，
     *          递减 category_tag_relations 中该博客涉及的 (分类, 标签) 组合计数及各自计数。
     *          删除服务器上的 .md 文件。
     * @param conn 数据库连接。
     * @param id   博客 ID。
     * @return 错误消息字符串（std::nullopt 表示成功）。
     */
    [[nodiscard]] auto delete_blog(
        pqxx::connection& conn,
        int               id)
    -> std::optional<std::string>;

    /**
     * @brief 保存博客及关联元数据，同时写入 .md 文件。
     * @details 保存博客信息至数据库，并附带元信息保存文件至磁盘。
     *          保存后为该博客的每个 (分类, 标签) 组合及各自累加计数。
     * @param conn 数据库连接。
     * @param blog 博客内容与元信息。
     * @return 成功返回新博客 ID；否则返回错误消息。
     */
    [[nodiscard]] auto save_blog(
        pqxx::connection& conn,
        BlogContent&      blog)
    -> std::expected<int, std::string>;

    /**
     * @brief 更新已有博客及关联元数据，同时覆盖 .md 文件。
     * @details 更新分类 / 标签各自计数及对应的组合计数。
     *          若标题发生变化，会删除旧 md 并写入新文件。
     * @param conn 数据库连接。
     * @param blog 博客内容与元信息。
     * @param id   博客 ID。
     * @return 错误消息字符串（std::nullopt 表示成功）。
     */
    [[nodiscard]] auto update_blog(
        pqxx::connection& conn,
        BlogContent&      blog,
        int               id)
    -> std::optional<std::string>;

} // namespace doc
