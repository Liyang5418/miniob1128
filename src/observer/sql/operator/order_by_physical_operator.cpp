/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2. */

#include <algorithm>

#include "common/log/log.h"
#include "sql/operator/order_by_physical_operator.h"

using namespace std;

RC OrderByPhysicalOperator::open(Trx *trx)
{
  rows_.clear();
  current_index_ = -1;

  if (children_.size() != 1) {
    LOG_WARN("order by operator should have exactly one child");
    return RC::INTERNAL;
  }

  PhysicalOperator *child = children_[0].get();
  RC                rc    = child->open(trx);
  if (OB_FAIL(rc)) {
    LOG_WARN("failed to open order by child. rc=%s", strrc(rc));
    return rc;
  }

  while ((rc = child->next()) == RC::SUCCESS) {
    Tuple *current_tuple = child->current_tuple();
    if (current_tuple == nullptr) {
      LOG_WARN("order by child returned a null tuple");
      return RC::INTERNAL;
    }

    SortRow row;
    rc = ValueListTuple::make(*current_tuple, row.tuple);
    if (OB_FAIL(rc)) {
      LOG_WARN("failed to materialize order by tuple. rc=%s", strrc(rc));
      return rc;
    }

    row.keys.reserve(order_by_expressions_.size());
    for (unique_ptr<Expression> &expression : order_by_expressions_) {
      Value value;
      rc = expression->get_value(*current_tuple, value);
      if (OB_FAIL(rc)) {
        LOG_WARN("failed to evaluate order by expression. rc=%s", strrc(rc));
        return rc;
      }
      row.keys.emplace_back(std::move(value));
    }
    rows_.emplace_back(std::move(row));
  }

  if (rc != RC::RECORD_EOF) {
    LOG_WARN("failed to read order by child. rc=%s", strrc(rc));
    return rc;
  }

  stable_sort(rows_.begin(), rows_.end(), [this](const SortRow &left, const SortRow &right) {
    for (size_t i = 0; i < order_by_expressions_.size(); ++i) {
      int result = left.keys[i].compare(right.keys[i]);
      if (result != 0) {
        return ascending_[i] ? result < 0 : result > 0;
      }
    }
    return false;
  });

  return RC::SUCCESS;
}

RC OrderByPhysicalOperator::next()
{
  ++current_index_;
  return current_index_ < static_cast<int>(rows_.size()) ? RC::SUCCESS : RC::RECORD_EOF;
}

RC OrderByPhysicalOperator::close()
{
  RC rc = RC::SUCCESS;
  if (!children_.empty()) {
    rc = children_[0]->close();
  }
  rows_.clear();
  current_index_ = -1;
  return rc;
}

Tuple *OrderByPhysicalOperator::current_tuple()
{
  if (current_index_ < 0 || current_index_ >= static_cast<int>(rows_.size())) {
    return nullptr;
  }
  return &rows_[current_index_].tuple;
}

RC OrderByPhysicalOperator::tuple_schema(TupleSchema &schema) const
{
  if (children_.empty()) {
    return RC::INTERNAL;
  }
  return children_[0]->tuple_schema(schema);
}
