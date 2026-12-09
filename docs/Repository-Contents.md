# 仓库内容与贡献文件

**中文** | [English](Repository-Contents.en.md)

完整源码包含产品、共享机制、引擎、接入、演示宿主、测试、构建工具和使用文档。单产品包范围由 `product.json` 和导出器决定。

## 随源码保留

- `products/`、`shared/`、`engines/`、`integration/` 和 `support/`，包括实现必需的 `internal/` 与 `detail/`。
- `third_party/` 的固定依赖源码及原始许可；演示字体与 OFL、锁文件和正式截图。
- CMake、构建脚本、测试、双语说明、公开 API 文档、使用技能和可编译模板。
- 根 MIT `LICENSE`、第三方声明、格式与版本管理规则。

`internal` 表示接口可见性，不表示缺少源码。测试属于完整仓库，即使单产品包不携带它们。

## 排除的生成与本地内容

不提交构建目录、交付 ZIP、对象/库/EXE、PDB、IDE 状态、用户预设、日志、缓存或凭据。`.gitignore` 只管理加入规则，不能替代内容审查。使用独立输出目录保存临时材料。

## 完整性与检查

`.gitattributes` 将自有文本规范为 LF，Windows 启动脚本按 CRLF 检出。第三方源码、字体和 PNG 保持原始字节。新增必要二进制资源时只对具体文件添加规则。

```powershell
git status --short --untracked-files=all
git diff --check
python -B tools/ci/VerifyDocs.py
python -B tools/UpdateUsageSkills.py --check
python -B tools/UpdateReadmeGallery.py --check
```

新增资料同步中英文导航、相对链接与导出清单。发布检查见[发布指南](Publishing.md)，代码要求见[贡献指南](../CONTRIBUTING.md)。
