module;

#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

module index;
import idx_binary_file;
import list;

namespace {
    std::vector<int> unique_values(const List *list) {
        if (list == nullptr) {
            throw std::invalid_argument("List is missing");
        }

        std::vector<int> values;
        values.reserve(list->size());
        for (const List *node = list->head->next; node != nullptr; node = node->next) {
            values.push_back(node->value);
        }
        std::sort(values.begin(), values.end());
        values.erase(std::unique(values.begin(), values.end()), values.end());
        return values;
    }
}

Index::Index(List *list) : Index() {
    const auto values = unique_values(list);
    if (!values.empty()) {
        build_balanced(values.data(), values.data() + values.size());
    }
}

Index::Index(const char *filename, List *list) : Index() {
    std::ifstream input(filename, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open index: " + std::string(filename));
    }

    const auto expected = unique_values(list);
    int count;
    if (!binary_file::read_int(input, count) || count < 0) {
        throw std::runtime_error("Invalid index header");
    }
    if (static_cast<std::size_t>(count) != expected.size()) {
        throw std::runtime_error("Index does not match the list");
    }

    for (int expected_value: expected) {
        int value;
        if (!binary_file::read_int(input, value) || value != expected_value) {
            throw std::runtime_error("Index does not match the list");
        }
    }

    int extra;
    if (binary_file::read_int(input, extra)) {
        throw std::runtime_error("Unexpected data after the index");
    }
    if (!expected.empty()) {
        build_balanced(expected.data(), expected.data() + expected.size());
    }
}

Index::~Index() {
    delete left;
    delete right;
}

void Index::add(List *node) {
    if (node == nullptr || node->head == node) {
        return;
    }

    Index *current = this;
    while (current->has_value_) {
        if (node->value == current->value_) {
            return;
        }

        Index *&child = node->value < current->value_ ? current->left : current->right;
        if (child == nullptr) {
            child = new Index();
        }
        current = child;
    }
    current->value_ = node->value;
    current->has_value_ = true;
}

SearchResult *Index::search(int target) const {
    auto result = std::make_unique<SearchResult>();
    const Index *node = this;
    while (node != nullptr && node->has_value_) {
        if (target == node->value_) {
            *result = SearchResult{.exact = target, .has_exact = true};
            break;
        }
        if (target < node->value_) {
            result->higher = node->value_;
            result->has_higher = true;
            node = node->left;
        } else {
            result->lower = node->value_;
            result->has_lower = true;
            node = node->right;
        }
    }
    return result.release();
}

std::vector<int> Index::sorted_values() const {
    std::vector<int> values;
    std::vector<const Index *> parents;
    const Index *node = has_value_ ? this : nullptr;

    while (node != nullptr || !parents.empty()) {
        while (node != nullptr) {
            parents.push_back(node);
            node = node->left;
        }
        node = parents.back();
        parents.pop_back();
        values.push_back(node->value_);
        node = node->right;
    }
    return values;
}

void Index::build_balanced(const int *first, const int *last) {
    const int *middle = first + (last - first) / 2;
    value_ = *middle;
    has_value_ = true;

    if (first != middle) {
        left = new Index();
        left->build_balanced(first, middle);
    }
    if (middle + 1 != last) {
        right = new Index();
        right->build_balanced(middle + 1, last);
    }
}

void Index::rebalance() {
    if (!has_value_) {
        return;
    }
    const auto values = sorted_values();
    Index balanced;
    balanced.build_balanced(values.data(), values.data() + values.size());

    std::swap(value_, balanced.value_);
    std::swap(left, balanced.left);
    std::swap(right, balanced.right);
}

void Index::serialize(const char *filename) const {
    const auto values = sorted_values();
    binary_file::save(filename, [&values](std::ostream &output) {
        binary_file::write_int(output, static_cast<int>(values.size()));
        for (int value: values) {
            binary_file::write_int(output, value);
        }
    });
}

void Index::extractToList(List *list) const {
    for (int value: sorted_values()) {
        list->add(value);
    }
}
