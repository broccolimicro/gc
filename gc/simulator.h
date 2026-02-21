#pragma once

#include "guarded_command.h"
#include <common/standard.h>

namespace gc {

struct FiringRule {
	TermIndex index;
	arithmetic::Region localAction;
	arithmetic::Region remoteAction;

	FiringRule();
	FiringRule(TermIndex index, arithmetic::Region localAction, arithmetic::Region remoteAction);
	~FiringRule();

	std::string to_string(const GuardedCommands &gc) const;
};

bool operator==(const FiringRule &f0, const FiringRule &f1);
bool operator!=(const FiringRule &f0, const FiringRule &f1);
bool operator<(const FiringRule &f0, const FiringRule &f1);
bool operator>(const FiringRule &f0, const FiringRule &f1);
bool operator<=(const FiringRule &f0, const FiringRule &f1);
bool operator>=(const FiringRule &f0, const FiringRule &f1);

struct EnabledRule {
	int index;
	vector<FiringRule> history;
	arithmetic::State guardAction;
	arithmetic::Region localAction;
	arithmetic::Region remoteAction;
	vector<int> mutex;
	bool vacuous;
	bool stable;

	EnabledRule();
	~EnabledRule();

	string to_string(const GuardedCommands &base);
};

struct Instability : EnabledRule {
	Instability();
	Instability(const EnabledRule &cause);
	~Instability();

	string to_string(const GuardedCommands &base);
};

struct Interference : pair<FiringRule, FiringRule> {
	Interference();
	Interference(const FiringRule &first, const FiringRule &second);
	~Interference();

	string to_string(const GuardedCommands &base);
};

struct Mutex : pair<EnabledRule, EnabledRule> {
	Mutex();
	Mutex(const EnabledRule &first, const EnabledRule &second);
	~Mutex();

	string to_string(const GuardedCommands &base);
};

struct Simulator {
	vector<Instability> instabilityErrors;
	vector<Interference> interferenceErrors;
	vector<Mutex> mutexErrors;

	vector<EnabledRule> loaded;
	vector<pair<int, int> > ready;
	FiringRule last;

	arithmetic::State encoding;
	arithmetic::State global;

	const GuardedCommands *base;

	Simulator();
	Simulator(const GuardedCommands *base);
	~Simulator();

	int enabled();
	arithmetic::State fire(int index);

	void reset();
	void wait();
	void run();
};

}
