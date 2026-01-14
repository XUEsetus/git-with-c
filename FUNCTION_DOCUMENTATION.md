# Gitlet 函数功能说明文档

## 目录
1. [项目概述](#项目概述)
2. [数据结构](#数据结构)
3. [函数分类](#函数分类)
4. [仓库管理函数](#仓库管理函数)
5. [Blob操作函数](#blob操作函数)
6. [Commit操作函数](#commit操作函数)
7. [暂存区操作函数](#暂存区操作函数)
8. [日志和状态函数](#日志和状态函数)
9. [检出和分支函数](#检出和分支函数)
10. [工具函数](#工具函数)

---

## 项目概述

Gitlet 是一个用 C 语言实现的轻量级版本控制系统，类似于 Git。它提供了基本的版本控制功能，包括仓库初始化、文件添加、提交、日志查看、分支管理等。

本项目采用模块化设计，主要包含以下模块：
- **仓库管理** (repo.c): 负责仓库的初始化、加载和管理
- **Blob操作** (blob.c): 管理文件内容对象
- **Commit操作** (commit.c): 管理提交对象
- **暂存区** (staging.c): 管理暂存区文件
- **工具函数** (utils.c): 提供通用工具函数
- **命令处理** (commands.c): 处理用户命令

---

## 数据结构

### Blob
```c
typedef struct {
    char path[MAX_PATH];      // 文件路径
    char sha1[SHA1_LENGTH];   // SHA1哈希值
    char *content;            // 文件内容
    size_t size;              // 内容大小
} Blob;
```
**说明**: Blob 对象表示仓库中的文件内容，存储文件的路径、哈希值和实际内容。

### Commit
```c
typedef struct {
    char sha1[SHA1_LENGTH];   // 提交的SHA1哈希值
    char message[MAX_MESSAGE]; // 提交消息
    char timestamp[32];       // 提交时间戳
    char parent[SHA1_LENGTH]; // 父提交的SHA1哈希值
    char merge_parent[SHA1_LENGTH]; // 合并父提交的SHA1哈希值
    Blob **blobs;             // 提交包含的blob数组
    int blob_count;           // blob数量
} Commit;
```
**说明**: Commit 对象表示一次提交，包含提交信息、时间戳、父提交引用以及该提交包含的所有文件快照。

### Branch
```c
typedef struct {
    char name[MAX_PATH];              // 分支名称
    char commit_sha1[SHA1_LENGTH];    // 分支指向的提交SHA1
} Branch;
```
**说明**: Branch 对象表示一个分支，包含分支名称和指向的提交。

### StagingArea
```c
typedef struct {
    Blob **blobs;        // 暂存的blob数组
    int count;           // 当前暂存的blob数量
    int capacity;         // 数组容量
} StagingArea;
```
**说明**: StagingArea 对象管理暂存区，存储待提交的文件。

### GitletRepo
```c
typedef struct {
    char repo_path[MAX_PATH];  // 仓库根目录路径
    char head[SHA1_LENGTH];    // HEAD指向的提交SHA1
    Branch *branches;          // 分支数组
    int branch_count;          // 分支数量
    int branch_capacity;       // 分支数组容量
    StagingArea staging;       // 暂存区
} GitletRepo;
```
**说明**: GitletRepo 对象表示整个仓库，包含仓库路径、HEAD引用、分支信息和暂存区。

---

## 函数分类

本项目的函数按功能分为以下几类：

1. **仓库管理函数**: 仓库的初始化、加载、释放和查询
2. **Blob操作函数**: 创建、保存、加载和释放blob对象
3. **Commit操作函数**: 创建、保存、加载和释放commit对象
4. **暂存区操作函数**: 添加、移除和查询暂存区文件
5. **日志和状态函数**: 显示提交历史和仓库状态
6. **检出和分支函数**: 检出文件、创建和切换分支
7. **工具函数**: SHA1哈希、文件操作、路径处理等

---

## 仓库管理函数

### `int gitlet_repo_exists(const char *path)`
**功能**: 检查指定路径是否存在Gitlet仓库

**参数**:
- `path`: 要检查的路径

**返回值**:
- `1`: 仓库存在
- `0`: 仓库不存在

**说明**: 通过检查 `.gitlet` 目录是否存在来判断仓库是否已初始化。

---

### `int gitlet_init(const char *path)`
**功能**: 在指定路径初始化一个新的Gitlet仓库

**参数**:
- `path`: 仓库初始化路径

**返回值**:
- `0`: 初始化成功
- `-1`: 初始化失败

**说明**:
1. 检查仓库是否已存在
2. 创建 `.gitlet` 目录结构（objects、refs/heads、staging）
3. 创建初始提交（消息为 "initial commit"）
4. 创建 HEAD 文件指向初始提交
5. 创建 master 分支
6. 创建 CURRENT_BRANCH 文件记录当前分支

**示例**:
```c
gitlet_init("/path/to/repo");
// 输出: Initialized empty Gitlet repository in /path/to/repo/.gitlet
```

---

### `GitletRepo* gitlet_repo_load(const char *path)`
**功能**: 从指定路径加载Gitlet仓库

**参数**:
- `path`: 仓库路径

**返回值**:
- 成功: 返回 `GitletRepo` 指针
- 失败: 返回 `NULL`

**说明**:
1. 检查仓库是否存在
2. 分配 `GitletRepo` 内存
3. 加载 HEAD 指向的提交
4. 加载所有分支信息
5. 加载暂存区内容

---

### `void gitlet_repo_free(GitletRepo *repo)`
**功能**: 释放仓库占用的内存

**参数**:
- `repo`: 要释放的仓库指针

**说明**:
1. 释放分支数组
2. 释放暂存区中的所有blob
3. 释放暂存区数组
4. 释放仓库结构体

---

### `char* gitlet_get_current_branch(const GitletRepo *repo)`
**功能**: 获取当前分支名称

**参数**:
- `repo`: 仓库指针

**返回值**:
- 成功: 返回当前分支名称字符串（需要调用者释放）
- 失败: 返回 `NULL`

**说明**: 从 `.gitlet/CURRENT_BRANCH` 文件读取当前分支名称。

---

### `int gitlet_update_head(const GitletRepo *repo, const char *commit_sha1)`
**功能**: 更新HEAD指向的提交

**参数**:
- `repo`: 仓库指针
- `commit_sha1`: 新的提交SHA1哈希值

**返回值**:
- `0`: 更新成功
- `-1`: 更新失败

**说明**: 将 `.gitlet/HEAD` 文件的内容更新为指定的提交SHA1。

---

### `int gitlet_update_branch(const GitletRepo *repo, const char *branch_name, const char *commit_sha1)`
**功能**: 更新分支指向的提交

**参数**:
- `repo`: 仓库指针
- `branch_name`: 分支名称
- `commit_sha1`: 新的提交SHA1哈希值

**返回值**:
- `0`: 更新成功
- `-1`: 更新失败

**说明**: 将指定分支文件的内容更新为新的提交SHA1。

---

### `int gitlet_update_current_branch(const GitletRepo *repo, const char *branch_name)`
**功能**: 更新当前分支名称

**参数**:
- `repo`: 仓库指针
- `branch_name`: 新的分支名称

**返回值**:
- `0`: 更新成功
- `-1`: 更新失败

**说明**: 将 `.gitlet/CURRENT_BRANCH` 文件的内容更新为新的分支名称。

---

## Blob操作函数

### `Blob* gitlet_blob_create(const char *path, const char *content, size_t size)`
**功能**: 创建一个新的Blob对象

**参数**:
- `path`: 文件路径
- `content`: 文件内容
- `size`: 内容大小

**返回值**:
- 成功: 返回 `Blob` 指针
- 失败: 返回 `NULL`

**说明**:
1. 分配Blob内存
2. 复制文件路径
3. 计算内容的SHA1哈希值
4. 复制文件内容

---

### `void gitlet_blob_free(Blob *blob)`
**功能**: 释放Blob占用的内存

**参数**:
- `blob`: 要释放的Blob指针

**说明**:
1. 释放blob的内容内存
2. 释放blob结构体本身

---

### `int gitlet_blob_save(const GitletRepo *repo, Blob *blob)`
**功能**: 将Blob保存到仓库的objects目录

**参数**:
- `repo`: 仓库指针
- `blob`: 要保存的Blob

**返回值**:
- `0`: 保存成功
- `-1`: 保存失败

**说明**:
1. 根据SHA1哈希值构造对象路径（前2位作为子目录，剩余38位作为文件名）
2. 创建必要的目录
3. 将blob内容写入文件

---

### `Blob* gitlet_blob_load(const GitletRepo *repo, const char *sha1)`
**功能**: 从仓库加载指定SHA1的Blob

**参数**:
- `repo`: 仓库指针
- `sha1`: Blob的SHA1哈希值

**返回值**:
- 成功: 返回 `Blob` 指针
- 失败: 返回 `NULL`

**说明**:
1. 根据SHA1构造对象路径
2. 读取文件内容
3. 创建并返回Blob对象

---

## Commit操作函数

### `void gitlet_commit_generate_sha1(Commit *commit)`
**功能**: 生成提交的SHA1哈希值

**参数**:
- `commit`: 提交对象

**说明**:
1. 构造提交字符串（包含消息、时间戳、父提交、blob信息）
2. 使用SHA1算法计算哈希值
3. 将哈希值存储到commit->sha1

---

### `Commit* gitlet_commit_create(const char *message, const char *parent, const char *merge_parent)`
**功能**: 创建一个新的提交对象

**参数**:
- `message`: 提交消息
- `parent`: 父提交的SHA1（可为NULL）
- `merge_parent`: 合并父提交的SHA1（可为NULL）

**返回值**:
- 成功: 返回 `Commit` 指针
- 失败: 返回 `NULL`

**说明**:
1. 分配Commit内存
2. 复制提交消息
3. 设置时间戳
4. 复制父提交和合并父提交的SHA1
5. 初始化blob数组
6. 生成提交的SHA1哈希值

---

### `void gitlet_commit_free(Commit *commit)`
**功能**: 释放Commit占用的内存

**参数**:
- `commit`: 要释放的Commit指针

**说明**:
1. 释放commit包含的所有blob
2. 释放blob数组
3. 释放commit结构体本身

---

### `int gitlet_commit_save(const GitletRepo *repo, Commit *commit)`
**功能**: 将Commit保存到仓库的objects目录

**参数**:
- `repo`: 仓库指针
- `commit`: 要保存的Commit

**返回值**:
- `0`: 保存成功
- `-1`: 保存失败

**说明**:
1. 根据SHA1哈希值构造对象路径
2. 创建必要的目录
3. 将commit信息序列化并写入文件

---

### `Commit* gitlet_commit_load(const GitletRepo *repo, const char *sha1)`
**功能**: 从仓库加载指定SHA1的Commit

**参数**:
- `repo`: 仓库指针
- `sha1`: Commit的SHA1哈希值

**返回值**:
- 成功: 返回 `Commit` 指针
- 失败: 返回 `NULL`

**说明**:
1. 根据SHA1构造对象路径
2. 读取文件内容
3. 解析提交信息
4. 加载提交包含的所有blob
5. 创建并返回Commit对象

---

## 暂存区操作函数

### `int gitlet_add(GitletRepo *repo, const char *file_path)`
**功能**: 将文件添加到暂存区

**参数**:
- `repo`: 仓库指针
- `file_path`: 文件路径

**返回值**:
- `0`: 添加成功
- `-1`: 添加失败

**说明**:
1. 检查文件是否存在
2. 读取文件内容
3. 创建blob对象
4. 将blob保存到暂存区
5. 更新暂存区状态

---

### `int gitlet_remove(GitletRepo *repo, const char *file_path)`
**功能**: 从暂存区移除文件

**参数**:
- `repo`: 仓库指针
- `file_path`: 文件路径

**返回值**:
- `0`: 移除成功
- `-1`: 移除失败

**说明**:
1. 在暂存区中查找指定文件
2. 如果找到，从暂存区移除
3. 释放相关内存

---

## 日志和状态函数

### `int gitlet_log(const GitletRepo *repo)`
**功能**: 显示提交历史

**参数**:
- `repo`: 仓库指针

**返回值**:
- `0`: 显示成功
- `-1`: 显示失败

**说明**:
1. 从HEAD开始
2. 遍历提交链（通过parent指针）
3. 显示每个提交的SHA1、时间戳和消息
4. 直到到达初始提交

**输出格式**:
```
===
commit <sha1>
Date: <timestamp>

<message>

===
```

---

### `int gitlet_status(const GitletRepo *repo)`
**功能**: 显示仓库状态

**参数**:
- `repo`: 仓库指针

**返回值**:
- `0`: 显示成功
- `-1`: 显示失败

**说明**:
1. 显示当前分支
2. 显示暂存区的文件
3. 显示未暂存的修改
4. 显示未跟踪的文件

**输出格式**:
```
=== Branches ===
master*

=== Staged Files ===
<file1>
<file2>

=== Removed Files ===
<file1>
<file2>

=== Modifications Not Staged For Commit ===
<file1> (modified)
<file2> (deleted)

=== Untracked Files ===
<file1>
<file2>
```

---

## 检出和分支函数

### `int gitlet_checkout_file(GitletRepo *repo, const char *file_path)`
**功能**: 检出指定文件（从HEAD提交）

**参数**:
- `repo`: 仓库指针
- `file_path`: 文件路径

**返回值**:
- `0`: 检出成功
- `-1`: 检出失败

**说明**:
1. 加载HEAD提交
2. 在提交的blob中查找指定文件
3. 如果找到，将文件内容写入工作目录

---

### `int gitlet_checkout_commit(GitletRepo *repo, const char *commit_sha1)`
**功能**: 检出到指定提交

**参数**:
- `repo`: 仓库指针
- `commit_sha1`: 提交的SHA1哈希值

**返回值**:
- `0`: 检出成功
- `-1`: 检出失败

**说明**:
1. 加载指定提交
2. 将提交中的所有文件写入工作目录
3. 更新HEAD指向该提交

---

### `int gitlet_checkout_branch(GitletRepo *repo, const char *branch_name)`
**功能**: 切换到指定分支

**参数**:
- `repo`: 仓库指针
- `branch_name`: 分支名称

**返回值**:
- `0`: 切换成功
- `-1`: 切换失败

**说明**:
1. 检查分支是否存在
2. 获取分支指向的提交
3. 检出该提交的所有文件
4. 更新HEAD和当前分支

---

### `int gitlet_branch(GitletRepo *repo, const char *branch_name)`
**功能**: 创建新分支

**参数**:
- `repo`: 仓库指针
- `branch_name`: 新分支名称

**返回值**:
- `0`: 创建成功
- `-1`: 创建失败

**说明**:
1. 检查分支是否已存在
2. 获取当前HEAD提交
3. 创建新分支文件，指向当前提交

---

### `int gitlet_branch_list(const GitletRepo *repo)`
**功能**: 列出所有分支

**参数**:
- `repo`: 仓库指针

**返回值**:
- `0`: 列出成功
- `-1`: 列出失败

**说明**:
1. 遍历仓库的所有分支
2. 显示每个分支名称
3. 标记当前分支（使用*号）

---

### `int gitlet_reset(GitletRepo *repo, const char *commit_sha1)`
**功能**: 重置当前分支到指定提交

**参数**:
- `repo`: 仓库指针
- `commit_sha1`: 提交的SHA1哈希值

**返回值**:
- `0`: 重置成功
- `-1`: 重置失败

**说明**:
1. 检出指定提交的所有文件
2. 更新当前分支指向该提交
3. 清空暂存区

---

### `int gitlet_merge(GitletRepo *repo, const char *branch_name)`
**功能**: 合并指定分支到当前分支

**参数**:
- `repo`: 仓库指针
- `branch_name`: 要合并的分支名称

**返回值**:
- `0`: 合并成功
- `-1`: 合并失败

**说明**:
1. 检查是否可以合并（无未提交的修改）
2. 获取两个分支的提交
3. 查找最近公共祖先
4. 合并文件内容
5. 创建合并提交

---

## 工具函数

### `void gitlet_sha1(const char *input, char *output)`
**功能**: 计算字符串的SHA1哈希值

**参数**:
- `input`: 输入字符串
- `output`: 输出缓冲区（至少41字节）

**说明**: 使用SHA1算法计算输入字符串的哈希值，结果以十六进制字符串形式输出。

---

### `char* gitlet_read_file(const char *path, size_t *size)`
**功能**: 读取文件内容

**参数**:
- `path`: 文件路径
- `size`: 输出参数，返回文件大小

**返回值**:
- 成功: 返回文件内容指针（需要调用者释放）
- 失败: 返回 `NULL`

**说明**:
1. 打开文件
2. 获取文件大小
3. 分配内存
4. 读取文件内容
5. 返回内容指针

---

### `int gitlet_write_file(const char *path, const char *content, size_t size)`
**功能**: 写入文件内容

**参数**:
- `path`: 文件路径
- `content`: 要写入的内容
- `size`: 内容大小

**返回值**:
- `0`: 写入成功
- `-1`: 写入失败

**说明**:
1. 打开文件（如果不存在则创建）
2. 写入内容
3. 关闭文件

---

### `int gitlet_file_exists(const char *path)`
**功能**: 检查文件是否存在

**参数**:
- `path`: 文件路径

**返回值**:
- `1`: 文件存在
- `0`: 文件不存在

---

### `int gitlet_is_directory(const char *path)`
**功能**: 检查路径是否为目录

**参数**:
- `path`: 路径

**返回值**:
- `1`: 是目录
- `0`: 不是目录

---

### `void gitlet_format_time(char *buffer, size_t size)`
**功能**: 格式化当前时间

**参数**:
- `buffer`: 输出缓冲区
- `size`: 缓冲区大小

**说明**: 将当前时间格式化为字符串（格式：Wed Dec 31 23:59:59 2024）。

---

### `int gitlet_mkdir_p(const char *path)`
**功能**: 递归创建目录

**参数**:
- `path`: 目录路径

**返回值**:
- `0`: 创建成功
- `-1`: 创建失败

**说明**: 类似于 `mkdir -p` 命令，递归创建所有必要的父目录。

---

### `int gitlet_copy_file(const char *src, const char *dst)`
**功能**: 复制文件

**参数**:
- `src`: 源文件路径
- `dst`: 目标文件路径

**返回值**:
- `0`: 复制成功
- `-1`: 复制失败

**说明**:
1. 打开源文件
2. 创建目标文件
3. 复制内容
4. 关闭文件

---

### `int gitlet_remove_recursive(const char *path)`
**功能**: 递归删除文件或目录

**参数**:
- `path`: 文件或目录路径

**返回值**:
- `0`: 删除成功
- `-1`: 删除失败

**说明**: 类似于 `rm -rf` 命令，递归删除文件或目录及其所有内容。

---

## 附录

### SHA1算法实现

本项目实现了完整的SHA1算法，包括以下函数：

- `SHA1_Transform()`: SHA1变换函数
- `SHA1_Init()`: 初始化SHA1上下文
- `SHA1_Update()`: 更新SHA1上下文
- `SHA1_Final()`: 完成SHA1计算

这些函数用于生成blob和commit的SHA1哈希值。

---

## 总结

Gitlet 项目提供了完整的版本控制功能，包括：

1. **仓库管理**: 初始化、加载和管理仓库
2. **对象存储**: 使用blob存储文件内容，使用commit存储版本信息
3. **暂存机制**: 支持文件的暂存和提交
4. **历史追踪**: 通过commit链追踪提交历史
5. **分支管理**: 支持创建、切换和列出分支
6. **检出操作**: 支持检出文件、提交和分支
7. **合并功能**: 支持分支合并

所有函数都遵循一致的错误处理模式，返回0表示成功，返回-1表示失败。内存管理清晰，所有动态分配的内存都有对应的释放函数。

---

**文档版本**: 1.0  
**最后更新**: 2024年  
**项目路径**: E:\Git-with-c