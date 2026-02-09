#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace bane {

class GaussianFile {
public:
    GaussianFile();
    explicit GaussianFile(const std::string& filename);
    ~GaussianFile();

    bool isValid() const;
    bool isGaussianOutput() const;

    // Backward-compatible API (returns copies).
    std::vector<std::string> getContent() const;
    std::string getLine(size_t lineNumber) const;

    // New zero-copy APIs.
    const std::vector<std::string>& getContentRef() const noexcept;
    const std::string& getLineRef(size_t lineNumber) const noexcept;

    // Cached line indices for substring lookups.
    const std::vector<size_t>& getLineIndicesContaining(const std::string& needle) const;

    std::string getFilename() const;
    size_t getLineCount() const;

    void setContent(const std::string& content);

private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

} // namespace bane
