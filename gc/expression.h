#pragma once

#include <arithmetic/expression.h>
#include <arithmetic/action.h>
#include <common/net.h>

namespace gc {

string emitComposition(const arithmetic::Action &expr, ucs::ConstNetlist nets);
string emitComposition(const arithmetic::Parallel &expr, ucs::ConstNetlist nets);
string emitComposition(const arithmetic::Choice &expr, ucs::ConstNetlist nets);
string emitComposition(const arithmetic::State &expr, ucs::ConstNetlist nets);
string emitComposition(const arithmetic::Region &expr, ucs::ConstNetlist nets);
string emitExpression(const arithmetic::Expression &expr, ucs::ConstNetlist nets);
string emitExpression(const arithmetic::State &expr, ucs::ConstNetlist nets);
string emitExpression(const arithmetic::Region &expr, ucs::ConstNetlist nets);

}
