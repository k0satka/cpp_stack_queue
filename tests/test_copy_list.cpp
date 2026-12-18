#include <gtest/gtest.h>
#include "copy_list.h"

TEST(CopyListTest, empty) {
    EXPECT_EQ(copy_list(nullptr), nullptr);
}

TEST(CopyListTest, single_node) {
    Node a{ &a, nullptr };
    Node* copy = copy_list(&a);

    ASSERT_NE(copy, nullptr);
    ASSERT_NE(copy, &a);
    EXPECT_EQ(copy->data, copy);
    EXPECT_EQ(copy->next, nullptr);
    EXPECT_EQ(a.data, &a);
    EXPECT_EQ(a.next, nullptr);

    delete copy;
}

TEST(CopyListTest, copy_and_restore) {
    Node d{ nullptr, nullptr };
    Node c{ nullptr, &d };
    Node b{ &c, &c };
    Node a{ &c, &b };
    c.data = &a;

    Node* copyA = copy_list(&a);
    ASSERT_NE(copyA, nullptr);
    Node* copyB = copyA->next;
    ASSERT_NE(copyB, nullptr);
    Node* copyC = copyB->next;
    ASSERT_NE(copyC, nullptr);
    Node* copyD = copyC->next;
    ASSERT_NE(copyD, nullptr);
    EXPECT_EQ(copyD->next, nullptr);

    ASSERT_NE(copyA, &a);
    ASSERT_NE(copyB, &b);
    ASSERT_NE(copyC, &c);
    ASSERT_NE(copyD, &d);
    EXPECT_EQ(copyA->data, copyC);
    EXPECT_EQ(copyB->data, copyC);
    EXPECT_EQ(copyC->data, copyA);
    EXPECT_EQ(copyD->data, nullptr);

    EXPECT_EQ(a.next, &b);
    EXPECT_EQ(b.next, &c);
    EXPECT_EQ(c.next, &d);
    EXPECT_EQ(d.next, nullptr);
    EXPECT_EQ(a.data, &c);
    EXPECT_EQ(b.data, &c);
    EXPECT_EQ(c.data, &a);
    EXPECT_EQ(d.data, nullptr);

    delete copyA;
    delete copyB;
    delete copyC;
    delete copyD;
}
