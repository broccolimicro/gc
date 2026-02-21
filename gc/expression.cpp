#include "expression.h"
#include <parse_cog/expression.h>
#include <interpret_arithmetic/export.h>

namespace gc {

string emitComposition(const arithmetic::Action &expr, ucs::ConstNetlist nets) {
	return arithmetic::export_assignment<parse_cog::assignment>(expr, nets).to_string();
}

string emitComposition(const arithmetic::Parallel &expr, ucs::ConstNetlist nets) {
	return arithmetic::export_composition<parse_cog::simple_composition>(expr, nets).to_string();
}

string emitComposition(const arithmetic::Choice &expr, ucs::ConstNetlist nets) {
	return arithmetic::export_composition<parse_cog::simple_composition>(expr, nets).to_string();
}

string emitComposition(const arithmetic::State &expr, ucs::ConstNetlist nets) {
	return arithmetic::export_composition<parse_cog::simple_composition>(expr, nets).to_string();
}

string emitComposition(const arithmetic::Region &expr, ucs::ConstNetlist nets) {
	return arithmetic::export_composition<parse_cog::simple_composition>(expr, nets).to_string();
}

string emitExpression(const arithmetic::Expression &expr, ucs::ConstNetlist nets) {
	return arithmetic::export_expression<parse_cog::expression>(expr, nets).to_string();
}

string emitExpression(const arithmetic::State &expr, ucs::ConstNetlist nets) {
	return arithmetic::export_expression<parse_cog::expression>(expr, nets).to_string();
}

}
