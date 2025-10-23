#pragma once

#include <string>
#include <vector>
#include <memory>

namespace bane {

class GaussianFile {
public:
    // 构造函数
    GaussianFile();  // 添加默认构造函数
    explicit GaussianFile(const std::string& filename);
    ~GaussianFile();

    // 文件检查
    bool isValid() const;
    bool isGaussianOutput() const;
    
    // 获取和设置内容
    std::vector<std::string> getContent() const;
    void setContent(const std::string& content);  // 添加setContent方法
    std::string getLine(size_t lineNumber) const;
    
    // 文件信息
    std::string getFilename() const;
    size_t getLineCount() const;

private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

} // namespace bane
