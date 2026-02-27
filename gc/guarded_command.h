#pragma once

#include <common/standard.h>
#include <arithmetic/expression.h>
#include <arithmetic/action.h>

namespace gc {

struct GuardedCommand {
	GuardedCommand();
	GuardedCommand(arithmetic::Expression guard, arithmetic::Choice action, arithmetic::Expression assume=arithmetic::Expression::vdd());
	GuardedCommand(arithmetic::Choice action, arithmetic::Expression assume=arithmetic::Expression::vdd());
	~GuardedCommand();

	arithmetic::Expression assume;
	arithmetic::Expression guard;
	arithmetic::Choice action;
};

struct Variable {
	Variable();
	Variable(string name, int region=0);
	~Variable();

	string name;
	int region;

	vector<int> remote;
};

struct GuardedCommands {
	string name;

	vector<Variable> vars;

	vector<GuardedCommand> rules;

	// This specifies the set of legal states
	// So if you want to make a and b mutually exclusive high,
	// then mutex would be ~a | ~b
	arithmetic::Expression mutex;

	GuardedCommands();
	~GuardedCommands();

	int netIndex(string name, bool define=false);
	int netIndex(string name) const;
	string netAt(int uid) const;
	int netCount() const;

	int create(Variable n);
	void connectRemote(int from, int to);

	vector<vector<int> > remoteGroups() const;
};

/* This points to the cube 'term' in the action of transition 'index' in a graph.
 * i.e. g.transitions[index].action.cubes[term]
 */
struct TermIndex
{
	TermIndex();
	TermIndex(int index, int term);
	~TermIndex();

	int index;
	int term;

	string to_string() const;
};

bool operator<(TermIndex i, TermIndex j);
bool operator>(TermIndex i, TermIndex j);
bool operator<=(TermIndex i, TermIndex j);
bool operator>=(TermIndex i, TermIndex j);
bool operator==(TermIndex i, TermIndex j);
bool operator!=(TermIndex i, TermIndex j);

}

