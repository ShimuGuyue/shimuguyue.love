-- ============================================================
-- 博客相关表
-- 所有表名均以 blog 开头，便于与其它模块的表区分。
-- 查询方向：博客-标签互查、博客-分类互查、分类查标签。
-- ============================================================

-- ============================================================
-- 博客表
-- ============================================================

CREATE TABLE blogs (
    id           SERIAL  PRIMARY KEY,
    title        TEXT    NOT NULL UNIQUE,
    description  TEXT    NOT NULL,
    update_time  DATE    NOT NULL DEFAULT CURRENT_DATE,
    content      TEXT    NOT NULL
);

COMMENT ON TABLE  blogs IS '博客表';
COMMENT ON COLUMN blogs.id          IS '主键，自增';
COMMENT ON COLUMN blogs.title       IS '博客标题，唯一';
COMMENT ON COLUMN blogs.description IS '描述';
COMMENT ON COLUMN blogs.update_time IS '更新时间（精确到日）';
COMMENT ON COLUMN blogs.content     IS '博客正文';

-- ============================================================
-- 博客分类表
-- ============================================================

CREATE TABLE blog_categories (
    id    SERIAL PRIMARY KEY,
    name  TEXT   NOT NULL UNIQUE,
    count INT    NOT NULL DEFAULT 0
);

COMMENT ON TABLE  blog_categories IS '博客分类表';
COMMENT ON COLUMN blog_categories.id    IS '主键，自增';
COMMENT ON COLUMN blog_categories.name  IS '分类名';
COMMENT ON COLUMN blog_categories.count IS '属于该分类的博客数';

-- ============================================================
-- 博客-分类关联表（多对多）
-- ============================================================

CREATE TABLE blogs_categories_relations (
    blog_id     INT NOT NULL REFERENCES blogs(id)           ON DELETE CASCADE,
    category_id INT NOT NULL REFERENCES blog_categories(id) ON DELETE CASCADE,
    PRIMARY KEY (blog_id, category_id)
);

COMMENT ON TABLE  blogs_categories_relations IS '博客-分类关联表';
COMMENT ON COLUMN blogs_categories_relations.blog_id     IS '关联 blogs.id';
COMMENT ON COLUMN blogs_categories_relations.category_id IS '关联 blog_categories.id';

-- 主键已支持“博客查分类”，此索引用于“分类查博客”
CREATE INDEX idx_blogs_categories_relations_category
    ON blogs_categories_relations (category_id);

-- ============================================================
-- 博客标签表
-- ============================================================

CREATE TABLE blog_tags (
    id    SERIAL PRIMARY KEY,
    name  TEXT   NOT NULL UNIQUE,
    count INT    NOT NULL DEFAULT 0
);

COMMENT ON TABLE  blog_tags IS '博客标签表';
COMMENT ON COLUMN blog_tags.id    IS '主键，自增';
COMMENT ON COLUMN blog_tags.name  IS '标签名';
COMMENT ON COLUMN blog_tags.count IS '使用该标签的博客数';

-- ============================================================
-- 博客-标签关联表（多对多）
-- ============================================================

CREATE TABLE blogs_tags_relations (
    blog_id INT NOT NULL REFERENCES blogs(id)     ON DELETE CASCADE,
    tag_id  INT NOT NULL REFERENCES blog_tags(id) ON DELETE CASCADE,
    PRIMARY KEY (blog_id, tag_id)
);

COMMENT ON TABLE  blogs_tags_relations IS '博客-标签关联表';
COMMENT ON COLUMN blogs_tags_relations.blog_id IS '关联 blogs.id';
COMMENT ON COLUMN blogs_tags_relations.tag_id  IS '关联 blog_tags.id';

-- 主键已支持“博客查标签”，此索引用于“标签查博客”
CREATE INDEX idx_blogs_tags_relations_tag
    ON blogs_tags_relations (tag_id);

-- ============================================================
-- 博客分类-标签关联表（多对多，带计数）
-- ============================================================
-- 记录“某个分类下有博客使用过某个标签”，count 为同时属于该分类与该标签的博客数。
-- 主键已支持“分类查标签”；不需要“按标签查分类”，因此不建立 tag_id 单列索引。
CREATE TABLE blog_categories_tags_relations (
    category_id INT NOT NULL REFERENCES blog_categories(id) ON DELETE CASCADE,
    tag_id      INT NOT NULL REFERENCES blog_tags(id)       ON DELETE CASCADE,
    count       INT NOT NULL DEFAULT 0,
    PRIMARY KEY (category_id, tag_id)
);

COMMENT ON TABLE  blog_categories_tags_relations IS '博客分类-标签关联表';
COMMENT ON COLUMN blog_categories_tags_relations.category_id IS '关联 blog_categories.id';
COMMENT ON COLUMN blog_categories_tags_relations.tag_id      IS '关联 blog_tags.id';
COMMENT ON COLUMN blog_categories_tags_relations.count       IS '同时属于该分类与该标签的博客数';
