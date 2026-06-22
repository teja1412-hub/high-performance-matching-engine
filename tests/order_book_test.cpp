#include <cstdint>
#include <gtest/gtest.h>
#include "order_book.h"
#include "side.h"

TEST(OrderBookTest, BasicMatch) {
    OrderBook book;
    book.addOrder(200, 150, Side::BUY);
    book.addOrder(175, 100, Side::SELL);

    EXPECT_EQ(book.getFills().size(), 1);
    EXPECT_EQ(book.getFills()[0].price, 200);
    EXPECT_EQ(book.getFills()[0].quantity, 100);
}

TEST(OrderBookTest, NoMatch) {
    OrderBook book;
    book.addOrder(175, 150, Side::BUY);
    book.addOrder(200, 100, Side::SELL);

    EXPECT_EQ(book.getFills().size(), 0);
}

TEST(OrderBookTest, PartialFill) {
    OrderBook book;
    book.addOrder(200, 100, Side::BUY);
    book.addOrder(175, 150, Side::SELL);

    EXPECT_EQ(book.getFills().size(), 1);
    EXPECT_EQ(book.getFills()[0].price, 200);
    EXPECT_EQ(book.getFills()[0].quantity, 100);

    uint64_t ask_id = book.getFills()[0].sell_order_id;

    EXPECT_TRUE(book.hasOrder(ask_id));
}

TEST(OrderBookTest, CancelOrder) {
    OrderBook book;
    uint64_t id = book.addOrder(200, 100, Side::BUY);
    EXPECT_TRUE(book.cancelOrder(id));
}

TEST(OrderBookTest, CancelNonExistentOrder) {
    OrderBook book;
    EXPECT_FALSE(book.cancelOrder(100));
}

TEST(OrderBookTest, MultiMatch) {
    OrderBook book;
    book.addOrder(200, 150, Side::BUY);
    book.addOrder(230, 150, Side::BUY);
    book.addOrder(290, 150, Side::SELL);
    book.addOrder(190, 150, Side::BUY);
    book.addOrder(270, 150, Side::SELL);
    uint64_t id1 = book.addOrder(160, 150, Side::BUY);
    uint64_t id2 = book.addOrder(155, 500, Side::SELL);

    EXPECT_EQ(book.getFills().size(), 4);
    EXPECT_EQ(book.getFills()[0].price, 230);
    EXPECT_EQ(book.getFills()[0].quantity, 150);
    EXPECT_EQ(book.getFills()[1].price, 200);
    EXPECT_EQ(book.getFills()[1].quantity, 150);
    EXPECT_EQ(book.getFills()[2].price, 190);
    EXPECT_EQ(book.getFills()[2].quantity, 150);
    EXPECT_EQ(book.getFills()[3].price, 160);
    EXPECT_EQ(book.getFills()[3].quantity, 50);

    EXPECT_FALSE(book.hasOrder(id2));
    EXPECT_TRUE(book.hasOrder(id1));
}

TEST(OrderBookTest, ExactMatch) {
    OrderBook book;
    uint64_t id1 = book.addOrder(200, 150, Side::BUY);
    uint64_t id2 = book.addOrder(190, 150, Side::SELL);

    EXPECT_EQ(book.getFills().size(), 1);
    EXPECT_FALSE(book.hasOrder(id1));
    EXPECT_FALSE(book.hasOrder(id2));
}

TEST(OrderBookTest, CrossMatch) {
    OrderBook book;
    uint64_t id1 = book.addOrder(190, 150, Side::SELL);
    book.cancelOrder(id1);
    EXPECT_FALSE(book.hasOrder(id1));
    uint64_t id2 = book.addOrder(200, 150, Side::BUY);
    EXPECT_TRUE(book.hasOrder(id2));

    EXPECT_EQ(book.getFills().size(), 0);
}