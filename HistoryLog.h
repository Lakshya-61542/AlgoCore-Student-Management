#ifndef HISTORY_LOG_H
#define HISTORY_LOG_H

#include <memory>
#include <string>

struct HistoryNode {
    std::string entry;
    std::unique_ptr<HistoryNode> next;

    explicit HistoryNode(const std::string& text);
};

class HistoryLog {
private:
    std::unique_ptr<HistoryNode> head;
    HistoryNode* tail;
    std::size_t count;

public:
    HistoryLog() noexcept;
    HistoryLog(const HistoryLog&) = delete;
    HistoryLog& operator=(const HistoryLog&) = delete;

    void add(const std::string& action);
    void display() const;
    bool empty() const noexcept;
    std::size_t size() const noexcept;
};

#endif
