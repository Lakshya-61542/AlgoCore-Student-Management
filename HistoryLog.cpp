#include "HistoryLog.h"

#include <iostream>
#include <utility>

HistoryNode::HistoryNode(const std::string& text)
    : entry(text), next(nullptr) {}

HistoryLog::HistoryLog() noexcept
    : head(nullptr), tail(nullptr), count(0) {}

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

bool HistoryLog::empty() const noexcept {
    return head == nullptr;
}

std::size_t HistoryLog::size() const noexcept {
    return count;
}
