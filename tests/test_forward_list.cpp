#include <gtest/gtest.h>
#include "tforwardlist.h"
#include <cstdint>
#include <memory>
#include <type_traits>

//вспомогательные типы

struct ForwardListCopyProbe {
    inline static int alive = 0;
    inline static int copies = 0;
    inline static int fail_at = 0;

    int value;

    explicit ForwardListCopyProbe(int v) : value(v) { ++alive; }

    ForwardListCopyProbe(const ForwardListCopyProbe& other) : value(other.value) {
        ++copies;
        if (fail_at != 0 && copies == fail_at) throw std::runtime_error("copy failed");
        ++alive;
    }

    ForwardListCopyProbe(ForwardListCopyProbe&&) = delete;
    ForwardListCopyProbe& operator=(const ForwardListCopyProbe&) = delete;
    ForwardListCopyProbe& operator=(ForwardListCopyProbe&&) = delete;

    ~ForwardListCopyProbe() noexcept { --alive; }

    static void reset() {
        copies = 0;
        fail_at = 0;
    }
};

struct ForwardListImmovable {
    inline static int alive = 0;
    int value;

    explicit ForwardListImmovable(int v) : value(v) {
        if (v < 0) throw std::runtime_error("construction failed");
        ++alive;
    }

    ForwardListImmovable(const ForwardListImmovable&) = delete;
    ForwardListImmovable(ForwardListImmovable&&) = delete;
    ForwardListImmovable& operator=(const ForwardListImmovable&) = delete;
    ForwardListImmovable& operator=(ForwardListImmovable&&) = delete;

    ~ForwardListImmovable() noexcept { --alive; }
};

struct alignas(64) ForwardListAlignedValue {
    int value;

    explicit ForwardListAlignedValue(int v) : value(v) {}
};

//базовые операции

TEST(TForwardListTest, default_constructor) {
    TForwardList<int> list;
    const TForwardList<int>& clist = list;

    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0u);
    EXPECT_THROW(list.front(), std::out_of_range);
    EXPECT_THROW(clist.front(), std::out_of_range);
    EXPECT_NO_THROW(list.pop_front());
    EXPECT_EQ(list.size(), 0u);
}

TEST(TForwardListTest, push_and_pop_front) {
    TForwardList<int> list;

    for (int i = 0; i < 100; i++)
        list.push_front(i);

    EXPECT_EQ(list.size(), 100u);

    for (int i = 99; i >= 0; i--) {
        ASSERT_FALSE(list.empty());
        EXPECT_EQ(list.front(), i);
        list.pop_front();
    }

    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0u);
}

TEST(TForwardListTest, pop_last) {
    TForwardList<int> list;
    list.push_front(10);
    list.pop_front();

    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.begin(), list.end());

    list.push_front(20);
    EXPECT_EQ(list.size(), 1u);
    EXPECT_EQ(list.front(), 20);
}

TEST(TForwardListTest, front_reference) {
    TForwardList<int> list;
    int& x = list.emplace_front(10);
    EXPECT_EQ(&x, &list.front());

    list.front() = 20;
    const TForwardList<int>& clist = list;

    EXPECT_EQ(clist.front(), 20);
    EXPECT_EQ(&clist.front(), &x);
}

TEST(TForwardListTest, clear_and_reuse) {
    TForwardList<int> list;
    for (int i = 0; i < 100; i++)
        list.push_front(i);

    list.clear();
    list.clear();

    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.size(), 0u);
    EXPECT_EQ(list.begin(), list.end());

    list.push_front(42);
    EXPECT_EQ(list.front(), 42);
    EXPECT_EQ(list.size(), 1u);
}

TEST(TForwardListTest, push_own_front) {
    TForwardList<int> list;
    list.push_front(10);
    list.push_front(list.front());

    EXPECT_EQ(list.size(), 2u);
    EXPECT_EQ(list.front(), 10);

    list.front() = 20;
    list.pop_front();
    EXPECT_EQ(list.front(), 10);
}

//итераторы

TEST(TForwardListTest, empty_iterator) {
    TForwardList<int> list;
    const TForwardList<int>& clist = list;

    EXPECT_EQ(list.begin(), list.end());
    EXPECT_EQ(clist.begin(), clist.end());
}

TEST(TForwardListTest, iterator_traversal) {
    TForwardList<int> list;
    for (int i = 5; i > 0; i--)
        list.push_front(i);

    for (int& x : list)
        x *= 2;

    auto it = list.begin();
    EXPECT_EQ(*it++, 2);
    EXPECT_EQ(*it, 4);
    EXPECT_EQ(*++it, 6);
    EXPECT_EQ(*++it, 8);
    EXPECT_EQ(*++it, 10);
    EXPECT_EQ(++it, list.end());
}

TEST(TForwardListTest, const_iterator) {
    TForwardList<ForwardListImmovable> list;
    list.emplace_front(20);
    list.emplace_front(10);

    const TForwardList<ForwardListImmovable>& clist = list;
    auto it = clist.begin();
    static_assert(std::is_same_v<decltype(*it), const ForwardListImmovable&>);

    EXPECT_EQ(it, list.begin());
    EXPECT_EQ(it++->value, 10);
    EXPECT_EQ(it->value, 20);
    EXPECT_EQ(++it, clist.end());
    EXPECT_EQ(std::distance(clist.begin(), clist.end()), 2);
}

//вставка и удаление после заданного элемента

TEST(TForwardListTest, insert_after) {
    TForwardList<int> list;
    list.push_front(30);
    list.push_front(10);

    auto first = list.begin();
    auto last = std::next(first);
    int x = 20;
    auto it = list.insert_after(first, x);

    EXPECT_EQ(list.size(), 3u);
    EXPECT_EQ(*it, 20);
    EXPECT_EQ(std::next(first), it);
    EXPECT_EQ(std::next(it), last);
    EXPECT_EQ(*last, 30);
}

TEST(TForwardListTest, insert_after_last) {
    TForwardList<int> list;
    list.push_front(1);

    auto it = list.begin();
    for (int i = 2; i <= 100; i++)
        it = list.insert_after(it, i);

    EXPECT_EQ(list.size(), 100u);
    EXPECT_EQ(*it, 100);
    EXPECT_EQ(++it, list.end());

    int expected = 1;
    for (int x : list)
        EXPECT_EQ(x, expected++);
}

TEST(TForwardListTest, emplace_after) {
    TForwardList<std::pair<int, int>> list;
    list.emplace_front(1, 2);

    auto it = list.emplace_after(list.begin(), 3, 4);
    EXPECT_EQ(it->first, 3);
    EXPECT_EQ(it->second, 4);

    it->second = 5;
    list.pop_front();
    EXPECT_EQ(list.front().second, 5);
}

TEST(TForwardListTest, insert_after_end) {
    TForwardList<int> list;
    EXPECT_THROW(list.emplace_after(list.end(), 10), std::out_of_range);
    EXPECT_TRUE(list.empty());

    list.push_front(20);
    EXPECT_THROW(list.insert_after(list.end(), 30), std::out_of_range);
    EXPECT_EQ(list.size(), 1u);
    EXPECT_EQ(list.front(), 20);
}

TEST(TForwardListTest, erase_after) {
    TForwardList<int> list;
    for (int i = 4; i > 0; i--)
        list.push_front(i);

    auto it = std::next(list.begin());
    auto next = list.erase_after(it);

    ASSERT_NE(next, list.end());
    EXPECT_EQ(*next, 4);
    EXPECT_EQ(std::next(it), next);
    EXPECT_EQ(list.size(), 3u);

    EXPECT_EQ(list.erase_after(it), list.end());
    EXPECT_EQ(std::next(it), list.end());
    EXPECT_EQ(list.size(), 2u);
    EXPECT_EQ(list.front(), 1);
    EXPECT_EQ(*it, 2);
}

TEST(TForwardListTest, erase_after_last) {
    TForwardList<int> list;
    EXPECT_EQ(list.erase_after(list.end()), list.end());

    list.push_front(10);
    EXPECT_EQ(list.erase_after(list.begin()), list.end());
    EXPECT_EQ(list.size(), 1u);
    EXPECT_EQ(list.front(), 10);
}

//разворот списка

TEST(TForwardListTest, reverse) {
    TForwardList<ForwardListImmovable> list;
    for (int i = 1; i <= 100; i++)
        list.emplace_front(i);

    auto first = list.begin();
    auto last = std::next(first, 99);
    list.reverse();

    EXPECT_EQ(list.size(), 100u);
    EXPECT_EQ(list.begin(), last);
    EXPECT_EQ(std::next(first), list.end());

    int expected = 1;
    for (const auto& x : list)
        EXPECT_EQ(x.value, expected++);

    list.reverse();
    EXPECT_EQ(list.begin(), first);
    EXPECT_EQ(list.front().value, 100);
}

TEST(TForwardListTest, reverse_empty_and_single) {
    TForwardList<int> list;
    list.reverse();
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.begin(), list.end());

    list.push_front(10);
    list.reverse();
    EXPECT_EQ(list.size(), 1u);
    EXPECT_EQ(list.front(), 10);
    EXPECT_EQ(std::next(list.begin()), list.end());
}

//правило пяти

TEST(TForwardListTest, copy_constructor) {
    TForwardList<int> list;
    for (int i = 0; i < 100; i++)
        list.push_front(i);

    TForwardList<int> list2(list);
    list.front() = 42;

    EXPECT_EQ(list2.size(), 100u);
    for (int i = 99; i >= 0; i--) {
        ASSERT_FALSE(list2.empty());
        EXPECT_EQ(list2.front(), i);
        list2.pop_front();
    }

    EXPECT_TRUE(list2.empty());
    EXPECT_EQ(list.size(), 100u);
    EXPECT_EQ(list.front(), 42);
}

TEST(TForwardListTest, copy_assignment) {
    TForwardList<int> list;
    list.push_front(2);
    list.push_front(1);

    TForwardList<int> list2;
    list2.push_front(42);
    list2 = list;
    list.clear();

    EXPECT_EQ(list2.size(), 2u);
    EXPECT_EQ(list2.front(), 1);
    list2.pop_front();
    EXPECT_EQ(list2.front(), 2);
}

TEST(TForwardListTest, copy_empty) {
    TForwardList<int> list;
    TForwardList<int> list2(list);
    EXPECT_TRUE(list2.empty());

    list2.push_front(10);
    list2 = list;
    EXPECT_TRUE(list2.empty());
    EXPECT_EQ(list2.begin(), list2.end());
}

TEST(TForwardListTest, self_copy_assignment) {
    TForwardList<int> list;
    list.push_front(2);
    list.push_front(1);

    list = list;

    EXPECT_EQ(list.size(), 2u);
    EXPECT_EQ(list.front(), 1);
    list.pop_front();
    EXPECT_EQ(list.front(), 2);
}

TEST(TForwardListTest, move_constructor) {
    TForwardList<ForwardListImmovable> list;
    auto& x = list.emplace_front(20);
    auto& y = list.emplace_front(10);

    TForwardList<ForwardListImmovable> list2(std::move(list));

    EXPECT_EQ(list2.size(), 2u);
    EXPECT_EQ(&list2.front(), &y);
    list2.pop_front();
    EXPECT_EQ(&list2.front(), &x);

    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.begin(), list.end());

    list.emplace_front(42);
    EXPECT_EQ(list.front().value, 42);
}

TEST(TForwardListTest, move_assignment) {
    const int n = ForwardListImmovable::alive;
    TForwardList<ForwardListImmovable> list;
    list.emplace_front(20);
    auto* p = &list.emplace_front(10);

    TForwardList<ForwardListImmovable> list2;
    list2.emplace_front(42);
    list2 = std::move(list);

    EXPECT_EQ(ForwardListImmovable::alive, n + 2);
    EXPECT_EQ(list2.size(), 2u);
    EXPECT_EQ(&list2.front(), p);
    EXPECT_EQ(std::next(list2.begin())->value, 20);

    EXPECT_TRUE(list.empty());
    EXPECT_EQ(list.begin(), list.end());
    list.emplace_front(30);
    EXPECT_EQ(list.front().value, 30);
}

TEST(TForwardListTest, self_move_assignment) {
    TForwardList<int> list;
    list.push_front(2);
    list.push_front(1);

    list = std::move(list);

    EXPECT_EQ(list.size(), 2u);
    EXPECT_EQ(list.front(), 1);
    list.pop_front();
    EXPECT_EQ(list.front(), 2);
}

//время жизни элементов и ограничения T

TEST(TForwardListTest, element_lifetime) {
    const int n = ForwardListImmovable::alive;

    {
        TForwardList<ForwardListImmovable> list;
        EXPECT_EQ(ForwardListImmovable::alive, n);

        for (int i = 0; i < 100; i++)
            list.emplace_front(i);

        EXPECT_EQ(ForwardListImmovable::alive, n + 100);
        list.clear();
        EXPECT_EQ(ForwardListImmovable::alive, n);

        list.emplace_front(1);
        list.emplace_after(list.begin(), 2);
        EXPECT_EQ(ForwardListImmovable::alive, n + 2);
    }

    EXPECT_EQ(ForwardListImmovable::alive, n);
}

TEST(TForwardListTest, pop_and_erase_destroy_elements) {
    const int n = ForwardListImmovable::alive;
    TForwardList<ForwardListImmovable> list;
    list.emplace_front(30);
    list.emplace_front(20);
    list.emplace_front(10);

    list.erase_after(list.begin());
    EXPECT_EQ(ForwardListImmovable::alive, n + 2);

    list.pop_front();
    EXPECT_EQ(ForwardListImmovable::alive, n + 1);
    EXPECT_EQ(list.front().value, 30);

    list.pop_front();
    EXPECT_EQ(ForwardListImmovable::alive, n);
}

TEST(TForwardListTest, over_aligned_type) {
    TForwardList<ForwardListAlignedValue> list;
    list.emplace_front(10);
    list.emplace_after(list.begin(), 20);

    for (const auto& x : list) {
        auto p = reinterpret_cast<std::uintptr_t>(&x);
        EXPECT_EQ(p % alignof(ForwardListAlignedValue), 0u);
    }
}

TEST(TForwardListTest, push_move_only) {
    TForwardList<std::unique_ptr<int>> list;
    list.push_front(std::make_unique<int>(10));

    auto ptr = std::make_unique<int>(20);
    list.insert_after(list.begin(), std::move(ptr));

    EXPECT_EQ(ptr, nullptr);
    EXPECT_EQ(list.size(), 2u);
    EXPECT_EQ(*list.front(), 10);
    list.pop_front();
    EXPECT_EQ(*list.front(), 20);
}

TEST(TForwardListTest, emplace_immovable) {
    TForwardList<ForwardListImmovable> list;
    auto& x = list.emplace_front(42);
    auto it = list.begin();

    for (int i = 0; i < 100; i++) {
        list.emplace_front(i);
        list.emplace_after(it, i);
    }

    EXPECT_EQ(list.size(), 201u);
    EXPECT_EQ(&*std::next(list.begin(), 100), &x);
    EXPECT_EQ(it->value, 42);
    EXPECT_EQ(std::next(it)->value, 99);
}

TEST(TForwardListTest, non_default_non_assignable_type) {
    ForwardListCopyProbe::reset();
    ForwardListCopyProbe a(10), b(20);
    TForwardList<ForwardListCopyProbe> list;
    list.push_front(a);
    list.insert_after(list.begin(), b);

    TForwardList<ForwardListCopyProbe> list2;
    list2 = list;

    EXPECT_EQ(list2.size(), 2u);
    EXPECT_EQ(list2.front().value, 10);
    EXPECT_EQ(std::next(list2.begin())->value, 20);
}

//проверка безопасности исключений

TEST(TForwardListTest, emplace_exception_safety) {
    const int n = ForwardListImmovable::alive;
    TForwardList<ForwardListImmovable> list;

    EXPECT_THROW(list.emplace_front(-1), std::runtime_error);
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(ForwardListImmovable::alive, n);

    auto* p = &list.emplace_front(20);
    list.emplace_front(10);
    auto it = list.begin();

    EXPECT_THROW(list.emplace_front(-1), std::runtime_error);
    EXPECT_THROW(list.emplace_after(it, -1), std::runtime_error);

    EXPECT_EQ(list.size(), 2u);
    EXPECT_EQ(list.begin(), it);
    EXPECT_EQ(&*std::next(it), p);
    EXPECT_EQ(ForwardListImmovable::alive, n + 2);
}

TEST(TForwardListTest, push_exception_safety) {
    ForwardListCopyProbe::reset();
    TForwardList<ForwardListCopyProbe> list;
    list.emplace_front(10);
    const int n = ForwardListCopyProbe::alive;

    ForwardListCopyProbe::fail_at = 1;
    EXPECT_THROW(list.push_front(list.front()), std::runtime_error);
    ForwardListCopyProbe::reset();

    EXPECT_EQ(list.size(), 1u);
    EXPECT_EQ(list.front().value, 10);
    EXPECT_EQ(ForwardListCopyProbe::alive, n);
}

TEST(TForwardListTest, insert_after_exception_safety) {
    ForwardListCopyProbe::reset();
    TForwardList<ForwardListCopyProbe> list;
    list.emplace_front(20);
    list.emplace_front(10);
    auto it = list.begin();
    auto next = std::next(it);
    const int n = ForwardListCopyProbe::alive;

    ForwardListCopyProbe::fail_at = 1;
    EXPECT_THROW(list.insert_after(it, list.front()), std::runtime_error);
    ForwardListCopyProbe::reset();

    EXPECT_EQ(list.size(), 2u);
    EXPECT_EQ(std::next(it), next);
    EXPECT_EQ(next->value, 20);
    EXPECT_EQ(ForwardListCopyProbe::alive, n);
}

TEST(TForwardListTest, copy_constructor_exception_safety) {
    ForwardListCopyProbe::reset();
    TForwardList<ForwardListCopyProbe> list;
    for (int i = 0; i < 100; i++)
        list.emplace_front(i);

    const int n = ForwardListCopyProbe::alive;
    ForwardListCopyProbe::fail_at = 35;
    EXPECT_THROW({ TForwardList<ForwardListCopyProbe> list2(list); }, std::runtime_error);
    ForwardListCopyProbe::reset();

    EXPECT_EQ(list.size(), 100u);
    EXPECT_EQ(list.front().value, 99);
    EXPECT_EQ(ForwardListCopyProbe::alive, n);
}

TEST(TForwardListTest, copy_assignment_exception_safety) {
    ForwardListCopyProbe::reset();
    TForwardList<ForwardListCopyProbe> list;
    list.emplace_front(3);
    list.emplace_front(2);
    list.emplace_front(1);

    TForwardList<ForwardListCopyProbe> list2;
    auto* p = &list2.emplace_front(42);

    const int n = ForwardListCopyProbe::alive;
    ForwardListCopyProbe::fail_at = 3;
    EXPECT_THROW(list2 = list, std::runtime_error);
    ForwardListCopyProbe::reset();

    EXPECT_EQ(list2.size(), 1u);
    EXPECT_EQ(&list2.front(), p);
    EXPECT_EQ(list2.front().value, 42);
    EXPECT_EQ(list.size(), 3u);
    EXPECT_EQ(list.front().value, 1);
    EXPECT_EQ(ForwardListCopyProbe::alive, n);
}
