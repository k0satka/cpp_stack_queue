#pragma once

struct Node {
    Node* data;
    Node* next;
};

inline Node* copy_list(Node* first) {
    if (first == nullptr) return nullptr;

    //1) делаем копии каждого элемента и вставляем в список
    Node* current = first;
    try {
        while (current != nullptr) {
            Node* copy = new Node{ nullptr, current->next };
            current->next = copy;
            current = copy->next;
        }
    }
    catch (...) { //отмена при ошибке
        while (first != current) {
            Node* copy = first->next;
            first->next = copy->next;
            delete copy;
            first = first->next;
        }
        throw;
    }

    //2) ключевой момент: восстанавливаем data в копиях
    current = first;
    while (current != nullptr) {
        if (current->data != nullptr)
            current->next->data = current->data->next; //!
        current = current->next->next;
    }

    //3) отделяем список копий
    Node* result = first->next;
    current = first;
    while (current != nullptr) {
        Node* copy = current->next;
        current->next = copy->next;
        if (current->next != nullptr)
            copy->next = current->next->next;
        current = current->next;
    }

    return result;
}
