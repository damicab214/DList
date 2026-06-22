#ifndef STRUKTURY_DLIST_H
#define STRUKTURY_DLIST_H
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <sstream>
#include <utility>

template<typename T>
struct Element {
    T value;
    std::unique_ptr<Element<T>> next;
    Element<T>* prev;
};

template<typename T>
class DList {
private:
    size_t size;
    int count;
    std::unique_ptr<Element<T>> head;
    Element<T>* tail;
    bool debug;
    std::function<void(const std::string&, const std::string&, const std::string&)> logger;

    void emit(const std::string& func, const std::string& level, const std::string& msg) const {
        if (logger) logger(func, level, msg);
    }

public:
    DList(bool debug = false)
        : size(0), count(0), head(nullptr), tail(nullptr), debug(debug) {}

    ~DList() {
        while (head) head = std::move(head->next);
        emit("~BiDirectionalList", "info", "list destroyed");
    }

    void SetLogger(std::function<void(const std::string&, const std::string&, const std::string&)> fn) {
        logger = std::move(fn);
        emit("SetLogger", "info", "logger attached");
    }

    bool Debug() const { return debug; }

    void PushFront(T value) {
        auto item = std::make_unique<Element<T>>();
        item->value = value;
        item->prev = nullptr;
        item->next = std::move(head);

        if (item->next) item->next->prev = item.get();
        else            tail = item.get();

        std::ostringstream os;
        os << item->value.name << " | " << item.get()
           << " | " << item->next.get() << " | " << item->prev;

        head = std::move(item);
        ++count;
        size += sizeof(Element<T>);
        emit("PushFront", "success", os.str());
    }

    void PushBack(T value) {
        auto item = std::make_unique<Element<T>>();
        item->value = value;
        item->next = nullptr;
        item->prev = tail;

        std::ostringstream os;
        os << item->value.name << " | " << item.get()
           << " | " << item->next.get() << " | " << item->prev;

        Element<T>* raw = item.get();
        if (tail) tail->next = std::move(item);
        else      head = std::move(item);
        tail = raw;

        ++count;
        size += sizeof(Element<T>);
        emit("PushBack", "success", os.str());
    }

    void PushAfter(const T& value, const T& dst) {
        if (!head) { PushFront(value); return; }

        Element<T>* after = Find(dst);
        if (!after) {
            emit("PushAfter", "error", "destination item NOT FOUND");
            throw std::out_of_range("destination item NOT FOUND");
        }

        auto item = std::make_unique<Element<T>>();
        item->value = value;
        item->prev = after;
        item->next = std::move(after->next);

        if (item->next) item->next->prev = item.get();
        else            tail = item.get();

        std::ostringstream os;
        os << item->value.name << " | " << item.get()
           << " | " << item->next.get() << " | " << item->prev;

        after->next = std::move(item);
        ++count;
        size += sizeof(Element<T>);
        emit("PushAfter", "success", os.str());
    }

    void PushBefore(const T& value, const T& dst) {
        if (!head) { PushFront(value); return; }

        Element<T>* before = Find(dst);
        if (!before) {
            emit("PushBefore", "error", "destination item NOT FOUND");
            throw std::out_of_range("destination item NOT FOUND");
        }

        auto item = std::make_unique<Element<T>>();
        item->value = value;
        item->prev = before->prev;

        Element<T>* prev_node = before->prev;
        if (prev_node) {
            item->next = std::move(prev_node->next);
            item->next->prev = item.get();

            std::ostringstream os;
            os << item->value.name << " | " << item.get()
               << " | " << item->next.get() << " | " << item->prev;
            emit("PushBefore", "success", os.str());

            prev_node->next = std::move(item);
        } else {
            item->next = std::move(head);
            item->next->prev = item.get();

            std::ostringstream os;
            os << item->value.name << " | " << item.get()
               << " | " << item->next.get() << " | " << item->prev;
            emit("PushBefore", "success", os.str());

            head = std::move(item);
        }

        ++count;
        size += sizeof(Element<T>);
    }

    T PopFront() {
        if (!head) {
            emit("PopFront", "error", "list is empty");
            throw std::out_of_range("list is empty");
        }

        std::ostringstream os;
        os << head->value.name << " | " << head.get()
           << " | " << head->next.get() << " | " << head->prev;

        std::unique_ptr<Element<T>> item = std::move(head);
        T value = std::move(item->value);
        head = std::move(item->next);
        if (head) head->prev = nullptr;
        else      tail = nullptr;

        --count;
        size -= sizeof(Element<T>);
        emit("PopFront", "success", os.str());
        return value;
    }

    T PopBack() {
        if (!tail) {
            emit("PopBack", "error", "list is empty");
            throw std::out_of_range("list is empty");
        }

        std::ostringstream os;
        os << tail->value.name << " | " << tail
           << " | nullptr | " << tail->prev;

        Element<T>* prev_node = tail->prev;
        std::unique_ptr<Element<T>> item;
        if (prev_node) {
            item = std::move(prev_node->next);
            prev_node->next = nullptr;
            tail = prev_node;
        } else {
            item = std::move(head);
            tail = nullptr;
        }

        T value = std::move(item->value);
        --count;
        size -= sizeof(Element<T>);
        emit("PopBack", "success", os.str());
        return value;
    }

    T PopSelect(const T& needle) {
        Element<T>* item = Find(needle);
        if (!item) {
            emit("PopSelect", "error", "destination of given item NOT FOUND");
            throw std::out_of_range("destination of given item NOT FOUND");
        }

        std::ostringstream os;
        os << item->value.name << " | " << item
           << " | " << item->next.get() << " | " << item->prev;

        Element<T>* next_raw  = item->next.get();
        Element<T>* prev_node = item->prev;

        std::unique_ptr<Element<T>> owned;
        if (prev_node) {
            owned = std::move(prev_node->next);
            prev_node->next = std::move(owned->next);
        } else {
            owned = std::move(head);
            head = std::move(owned->next);
        }

        if (next_raw) next_raw->prev = prev_node;
        else          tail = prev_node;

        T value = std::move(owned->value);
        --count;
        size -= sizeof(Element<T>);
        emit("PopSelect", "success", os.str());
        return value;
    }

    T Head() {
        if (!head) {
            emit("Head", "error", "list is empty");
            throw std::out_of_range("list is empty");
        }
        return head->value;
    }

    T Tail() {
        if (!tail) {
            emit("Tail", "error", "list is empty");
            throw std::out_of_range("list is empty");
        }
        return tail->value;
    }

    void Print() {
        Element<T>* it = head.get();
        while (it != nullptr) {
            std::ostringstream os;
            os << it->value.name << " | " << it
               << " | " << it->next.get()
               << " | " << it->prev;
            emit("Print", "info", os.str());
            it = it->next.get();
        }
    }

    Element<T>* Find(const T& value) {
        Element<T>* s_head = head.get();
        Element<T>* s_tail = tail;
        while (s_head != nullptr && s_tail != nullptr) {
            if (s_head->value == value) {
                std::ostringstream os;
                os << s_head->value.name << " | " << s_head
                   << " | " << s_head->next.get() << " | " << s_head->prev;
                emit("Find", "success", os.str());
                return s_head;
            }
            if (s_tail->value == value) {
                std::ostringstream os;
                os << s_tail->value.name << " | " << s_tail
                   << " | " << s_tail->next.get() << " | " << s_tail->prev;
                emit("Find", "success", os.str());
                return s_tail;
            }
            if (s_head == s_tail) break;
            if (s_head->next.get() == s_tail) break;
            s_head = s_head->next.get();
            s_tail = s_tail->prev;
        }
        emit("Find", "info", "value not found");
        return nullptr;
    }

    size_t Size() const { return size; }
    int Count() const { return count; }
};
#endif
