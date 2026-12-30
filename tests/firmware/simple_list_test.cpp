#include <gtest/gtest.h>

#include "SimpleList.h"

// `swap()` copies items smaller than 24 bytes in place, but relinks the
// nodes of items of 24 bytes or more. Both behaviors get tested.
struct SmallItem {
  int value = 0;
};

struct LargeItem {
  int value = 0;
  char padding[28] = { 0 };
};

static_assert(sizeof(SmallItem) < 24, "SmallItem must be smaller than 24 bytes");
static_assert(sizeof(LargeItem) >= 24, "LargeItem must be 24 bytes or more");

template<typename T>
T makeItem(int value);

template<>
SmallItem makeItem<SmallItem>(int value) {
  SmallItem item;

  item.value = value;
  return item;
}

template<>
LargeItem makeItem<LargeItem>(int value) {
  LargeItem item;

  item.value = value;
  return item;
}

template<typename T>
int compareItems(T& a, T& b) {
  return a.value - b.value;
}

template<typename T>
class SimpleListTest : public ::testing::Test {
  protected:
    SimpleList<T> list;
};

using ItemTypes = ::testing::Types<SmallItem, LargeItem>;
TYPED_TEST_SUITE(SimpleListTest, ItemTypes);

// add, get, getFirst, getLast, out-of-range indexes

TYPED_TEST(SimpleListTest, AddAppendsItemsToTheEnd) {
  this->list.add(makeItem<TypeParam>(1));
  EXPECT_EQ(this->list.get(0).value, 1);

  this->list.add(makeItem<TypeParam>(2));
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 2);
}

TYPED_TEST(SimpleListTest, AddAtAnIndexInsertsWithoutDisturbingOtherItems) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  this->list.add(1, makeItem<TypeParam>(99));

  ASSERT_EQ(this->list.size(), 4);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 99);
  EXPECT_EQ(this->list.get(2).value, 2);
  EXPECT_EQ(this->list.get(3).value, 3);
}

TYPED_TEST(SimpleListTest, AddAtOutOfRangeIndexIsANoOp) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  this->list.add(-1, makeItem<TypeParam>(99));
  this->list.add(this->list.size(), makeItem<TypeParam>(99));

  ASSERT_EQ(this->list.size(), 2);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 2);
}

TYPED_TEST(SimpleListTest, GetOnEmptyListReturnsDefaultItem) {
  EXPECT_EQ(this->list.get(0).value, 0);
  EXPECT_EQ(this->list.getFirst().value, 0);
  EXPECT_EQ(this->list.getLast().value, 0);
}

TYPED_TEST(SimpleListTest, GetOutOfRangeIndexReturnsDefaultItem) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  EXPECT_EQ(this->list.get(-1).value, 0);
  EXPECT_EQ(this->list.get(2).value, 0);
}

TYPED_TEST(SimpleListTest, GetFirstAndGetLastOnASingleItemList) {
  this->list.add(makeItem<TypeParam>(42));

  EXPECT_EQ(this->list.getFirst().value, 42);
  EXPECT_EQ(this->list.getLast().value, 42);
}

TYPED_TEST(SimpleListTest, GetFirstAndGetLastOnALongerList) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  EXPECT_EQ(this->list.getFirst().value, 1);
  EXPECT_EQ(this->list.getLast().value, 3);
}

// replace

TYPED_TEST(SimpleListTest, ReplaceOverwritesTheItemAtTheIndex) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  this->list.replace(1, makeItem<TypeParam>(99));

  ASSERT_EQ(this->list.size(), 3);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 99);
  EXPECT_EQ(this->list.get(2).value, 3);
}

// remove, removeFirst, removeLast

TYPED_TEST(SimpleListTest, RemoveAtTheStart) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  this->list.remove(0);

  ASSERT_EQ(this->list.size(), 2);
  EXPECT_EQ(this->list.get(0).value, 2);
  EXPECT_EQ(this->list.get(1).value, 3);
}

TYPED_TEST(SimpleListTest, RemoveInTheMiddle) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  this->list.remove(1);

  ASSERT_EQ(this->list.size(), 2);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 3);
}

TYPED_TEST(SimpleListTest, RemoveAtTheEnd) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  this->list.remove(2);

  ASSERT_EQ(this->list.size(), 2);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 2);
}

TYPED_TEST(SimpleListTest, RemoveFirstDropsTheFirstItem) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  this->list.removeFirst();

  ASSERT_EQ(this->list.size(), 1);
  EXPECT_EQ(this->list.get(0).value, 2);
}

TYPED_TEST(SimpleListTest, RemoveLastDropsTheLastItem) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  this->list.removeLast();

  ASSERT_EQ(this->list.size(), 1);
  EXPECT_EQ(this->list.get(0).value, 1);
}

// sort, read from the start afterwards

TYPED_TEST(SimpleListTest, SortOrdersADescendingList) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.add(makeItem<TypeParam>(3));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(1));

  this->list.sort();

  ASSERT_EQ(this->list.size(), 3);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 2);
  EXPECT_EQ(this->list.get(2).value, 3);
}

TYPED_TEST(SimpleListTest, SortOrdersAShuffledList) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(4));
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(3));

  this->list.sort();

  ASSERT_EQ(this->list.size(), 4);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 2);
  EXPECT_EQ(this->list.get(2).value, 3);
  EXPECT_EQ(this->list.get(3).value, 4);
}

TYPED_TEST(SimpleListTest, SortHandlesDuplicateValues) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  this->list.sort();

  ASSERT_EQ(this->list.size(), 3);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 2);
  EXPECT_EQ(this->list.get(2).value, 2);
}

TYPED_TEST(SimpleListTest, SortOfAnAlreadySortedListKeepsItSorted) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  this->list.sort();

  ASSERT_EQ(this->list.size(), 3);
  EXPECT_EQ(this->list.get(0).value, 1);
  EXPECT_EQ(this->list.get(1).value, 2);
  EXPECT_EQ(this->list.get(2).value, 3);
}

// insert in a sorted list: before, between and after the items.

TYPED_TEST(SimpleListTest, InsertBeforeAllItems) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.insert(makeItem<TypeParam>(10));
  this->list.insert(makeItem<TypeParam>(20));
  this->list.insert(makeItem<TypeParam>(30));

  this->list.insert(makeItem<TypeParam>(5));

  ASSERT_EQ(this->list.size(), 4);
  EXPECT_EQ(this->list.get(0).value, 5);
  EXPECT_EQ(this->list.get(1).value, 10);
  EXPECT_EQ(this->list.get(2).value, 20);
  EXPECT_EQ(this->list.get(3).value, 30);
}

TYPED_TEST(SimpleListTest, InsertBetweenItems) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.insert(makeItem<TypeParam>(10));
  this->list.insert(makeItem<TypeParam>(20));
  this->list.insert(makeItem<TypeParam>(30));

  this->list.insert(makeItem<TypeParam>(15));

  ASSERT_EQ(this->list.size(), 4);
  EXPECT_EQ(this->list.get(0).value, 10);
  EXPECT_EQ(this->list.get(1).value, 15);
  EXPECT_EQ(this->list.get(2).value, 20);
  EXPECT_EQ(this->list.get(3).value, 30);
}

TYPED_TEST(SimpleListTest, InsertAfterAllItems) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.insert(makeItem<TypeParam>(10));
  this->list.insert(makeItem<TypeParam>(20));
  this->list.insert(makeItem<TypeParam>(30));

  this->list.insert(makeItem<TypeParam>(35));

  ASSERT_EQ(this->list.size(), 4);
  EXPECT_EQ(this->list.get(0).value, 10);
  EXPECT_EQ(this->list.get(1).value, 20);
  EXPECT_EQ(this->list.get(2).value, 30);
  EXPECT_EQ(this->list.get(3).value, 35);
}

// search, binSearch, has, count

TYPED_TEST(SimpleListTest, SearchBinSearchHasAndCountFindAMatch) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.insert(makeItem<TypeParam>(10));
  this->list.insert(makeItem<TypeParam>(20));
  this->list.insert(makeItem<TypeParam>(30));

  TypeParam needle = makeItem<TypeParam>(20);

  EXPECT_EQ(this->list.search(needle), 1);
  EXPECT_EQ(this->list.binSearch(needle), 1);
  EXPECT_TRUE(this->list.has(needle));
  EXPECT_EQ(this->list.count(needle), 1);
}

TYPED_TEST(SimpleListTest, HasReturnsFalseForAMissingValueOnASortedList) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.insert(makeItem<TypeParam>(10));
  this->list.insert(makeItem<TypeParam>(20));
  this->list.insert(makeItem<TypeParam>(30));

  EXPECT_FALSE(this->list.has(makeItem<TypeParam>(99)));
}

TYPED_TEST(SimpleListTest, SearchBinSearchHasAndCountWithoutACompareFunction) {
  this->list.add(makeItem<TypeParam>(10));
  this->list.add(makeItem<TypeParam>(20));

  TypeParam needle = makeItem<TypeParam>(10);

  EXPECT_EQ(this->list.search(needle), -1);
  EXPECT_EQ(this->list.binSearch(needle), -1);
  EXPECT_FALSE(this->list.has(needle));
  EXPECT_EQ(this->list.count(needle), -1);
}

// clear, shift, pop, moveToEnd on lists with two or more items

TYPED_TEST(SimpleListTest, ClearEmptiesTheList) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  this->list.clear();

  EXPECT_EQ(this->list.size(), 0);
  EXPECT_TRUE(this->list.isEmpty());

  // The list stays usable after clear().
  this->list.add(makeItem<TypeParam>(3));
  EXPECT_EQ(this->list.get(0).value, 3);
}

TYPED_TEST(SimpleListTest, ShiftRemovesAndReturnsTheFirstItem) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  TypeParam shifted = this->list.shift();

  EXPECT_EQ(shifted.value, 1);
  ASSERT_EQ(this->list.size(), 1);
  EXPECT_EQ(this->list.get(0).value, 2);
}

TYPED_TEST(SimpleListTest, PopRemovesAndReturnsTheLastItem) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  TypeParam popped = this->list.pop();

  EXPECT_EQ(popped.value, 2);
  ASSERT_EQ(this->list.size(), 1);
  EXPECT_EQ(this->list.get(0).value, 1);
}

TYPED_TEST(SimpleListTest, MoveToEndMovesTheFirstItemToTheEnd) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  this->list.moveToEnd();

  ASSERT_EQ(this->list.size(), 3);
  EXPECT_EQ(this->list.get(0).value, 2);
  EXPECT_EQ(this->list.get(1).value, 3);
  EXPECT_EQ(this->list.get(2).value, 1);
}

TYPED_TEST(SimpleListTest, HasReturnsFalseForAMissingValueOnAnUnsortedList) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.add(makeItem<TypeParam>(20));
  this->list.add(makeItem<TypeParam>(10));

  EXPECT_FALSE(this->list.has(makeItem<TypeParam>(99)));
}

// searchNext

TYPED_TEST(SimpleListTest, SearchNextWithoutAMatchReturnsMinusOne) {
  this->list.setCompare(&compareItems<TypeParam>);

  EXPECT_EQ(this->list.searchNext(makeItem<TypeParam>(99)), -1);

  this->list.add(makeItem<TypeParam>(10));
  this->list.add(makeItem<TypeParam>(20));

  EXPECT_EQ(this->list.searchNext(makeItem<TypeParam>(99)), -1);

  // The last read item is now cached.
  EXPECT_EQ(this->list.get(1).value, 20);
  EXPECT_EQ(this->list.searchNext(makeItem<TypeParam>(99)), -1);
}

TYPED_TEST(SimpleListTest, SearchNextStartsFromTheBeginningAfterARemove) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.add(makeItem<TypeParam>(10));
  this->list.add(makeItem<TypeParam>(20));
  this->list.add(makeItem<TypeParam>(30));

  EXPECT_EQ(this->list.get(2).value, 30);
  this->list.remove(2);

  EXPECT_EQ(this->list.searchNext(makeItem<TypeParam>(10)), 0);
}

// cache and bounds

TYPED_TEST(SimpleListTest, AddAtIndexZeroRightAfterAReadLeavesLaterReadsRight) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));

  EXPECT_EQ(this->list.get(1).value, 2);
  this->list.add(0, makeItem<TypeParam>(99));

  EXPECT_EQ(this->list.get(1).value, 1);
  EXPECT_EQ(this->list.get(2).value, 2);
}


TYPED_TEST(SimpleListTest, SearchWithoutAMatchReturnsMinusOne) {
  EXPECT_EQ(this->list.search(makeItem<TypeParam>(1)), -1);

  this->list.setCompare(&compareItems<TypeParam>);
  this->list.add(makeItem<TypeParam>(10));
  this->list.add(makeItem<TypeParam>(20));

  EXPECT_EQ(this->list.search(makeItem<TypeParam>(99)), -1);
}

TYPED_TEST(SimpleListTest, AddAtIndexZeroKeepsTheRestOfTheList) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.add(makeItem<TypeParam>(2));
  this->list.add(makeItem<TypeParam>(3));

  this->list.add(0, makeItem<TypeParam>(99));

  ASSERT_EQ(this->list.size(), 4);
  EXPECT_EQ(this->list.get(0).value, 99);
  EXPECT_EQ(this->list.get(1).value, 1);
  EXPECT_EQ(this->list.get(2).value, 2);
  EXPECT_EQ(this->list.get(3).value, 3);
}

TYPED_TEST(SimpleListTest, InsertBeforeAnItemThatWasJustReadLeavesLaterReadsRight) {
  this->list.setCompare(&compareItems<TypeParam>);
  this->list.insert(makeItem<TypeParam>(10));
  this->list.insert(makeItem<TypeParam>(20));
  this->list.insert(makeItem<TypeParam>(30));

  // The read below caches the node at index 2 (30), which insert() does
  // not invalidate.
  EXPECT_EQ(this->list.get(2).value, 30);

  // Inserting before the cached node shifts every later index, including
  // the cached one.
  this->list.insert(makeItem<TypeParam>(5));

  ASSERT_EQ(this->list.size(), 4);

  // Read the shifted index directly, without reading the earlier indexes
  // first: reading from the start would reset the cache and hide the bug.
  EXPECT_EQ(this->list.get(2).value, 20);
}

TYPED_TEST(SimpleListTest, AddAfterRemovingTheOnlyItem) {
  this->list.add(makeItem<TypeParam>(1));
  this->list.removeFirst();

  this->list.add(makeItem<TypeParam>(2));

  ASSERT_EQ(this->list.size(), 1);
  EXPECT_EQ(this->list.get(0).value, 2);
}

TEST(SimpleListLargeItemTest, GetLastRightAfterSortingLargeItemsReturnsTheLastItem) {
  SimpleList<LargeItem> list;

  list.add(makeItem<LargeItem>(30));
  list.add(makeItem<LargeItem>(10));
  list.add(makeItem<LargeItem>(20));

  // setCompare() sorts the list, swapping (and relinking) large items.
  list.setCompare(&compareItems<LargeItem>);

  EXPECT_EQ(list.getLast().value, 30);
}

TYPED_TEST(SimpleListTest, MoveToEndOnASingleItemListKeepsTheItemAndClearWorksAfterIt) {
  this->list.add(makeItem<TypeParam>(1));

  this->list.moveToEnd();

  ASSERT_EQ(this->list.size(), 1);
  EXPECT_EQ(this->list.getFirst().value, 1);

  this->list.clear();

  EXPECT_EQ(this->list.size(), 0);
  EXPECT_TRUE(this->list.isEmpty());
}
