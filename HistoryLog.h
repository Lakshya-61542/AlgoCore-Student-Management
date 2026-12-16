#ifndef HISTORY_LOG_H
#define HISTORY_LOG_H

#include <cstddef>
#include <memory>
#include <string>

// Stores one timestamped action and uniquely owns the next node in the list.
struct HistoryNode {
    std::string entry;
    std::unique_ptr<HistoryNode> next;

    // Creates a history node containing the supplied action text.
    explicit HistoryNode(const std::string& text);
};

// Maintains an append-only singly linked list of actions for the current session.
class HistoryLog {
private:
    std::unique_ptr<HistoryNode> head;
    HistoryNode* tail;
    std::size_t count;

public:
    // Creates an empty history list.
    HistoryLog() noexcept;
    HistoryLog(const HistoryLog&) = delete;
    HistoryLog& operator=(const HistoryLog&) = delete;

    // Appends an action to the tail in constant time.
    void add(const std::string& action);

    // Prints all history entries from oldest to newest.
    void display() const;

    // Returns true when the list contains no entries.
    bool empty() const noexcept;

    // Returns the number of entries in the list.
    std::size_t size() const noexcept;
};

#endif
