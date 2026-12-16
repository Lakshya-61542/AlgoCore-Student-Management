#include "HistoryLog.h"

#include <iostream>
#include <utility>

// Creates a history node containing the supplied action text.
HistoryNode::HistoryNode(const std::string& text)
    : entry(text), next(nullptr) {}

// Creates an empty history list.
HistoryLog::HistoryLog() noexcept
    : head(nullptr), tail(nullptr), count(0) {}

// Appends an action to the tail in constant time.
void HistoryLog::add(const std::string& action) {
    auto node = std::make_unique<HistoryNode>(action);
    HistoryNode* newTail = node.get();
    if (!head) {
        head = std::move(node);
    } else {
        tail->next = std::move(node);
    }
    tail = newTail;
    ++count;
}

// Prints all history entries from oldest to newest.
void HistoryLog::display() const {
    if (!head) {
        std::cout << "No actions recorded in this session yet.\n";
        return;
    }
    std::cout << "\n========== ACTION HISTORY (oldest first) ==========\n";
    const HistoryNode* current = head.get();
    std::size_t number = 1;
    while (current != nullptr) {
        std::cout << number++ << ". " << current->entry << '\n';
        current = current->next.get();
    }
}

// Returns true when the list contains no entries.
bool HistoryLog::empty() const noexcept {
    return head == nullptr;
}

// Returns the number of entries in the list.
std::size_t HistoryLog::size() const noexcept {
    return count;
}
