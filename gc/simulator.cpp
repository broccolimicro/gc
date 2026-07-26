#include "simulator.h"
#include <common/message.h>

namespace gc {

FiringRule::FiringRule() {
}

FiringRule::FiringRule(TermIndex index, arithmetic::Region localAction, arithmetic::Region remoteAction) {
	this->index = index;
	this->localAction = localAction;
	this->remoteAction = remoteAction;
}

FiringRule::~FiringRule() {
}

std::string FiringRule::to_string(const GuardedCommands &gc) const {
	return index.to_string() + ":" + arithmetic::Choice(localAction).to_string(false, gc);
}

bool operator==(const FiringRule &f0, const FiringRule &f1) {
	return f0.index == f1.index;
}

bool operator!=(const FiringRule &f0, const FiringRule &f1) {
	return f0.index != f1.index;
}

bool operator<(const FiringRule &f0, const FiringRule &f1) {
	return f0.index < f1.index;
}

bool operator>(const FiringRule &f0, const FiringRule &f1) {
	return f0.index > f1.index;
}

bool operator<=(const FiringRule &f0, const FiringRule &f1) {
	return f0.index <= f1.index;
}

bool operator>=(const FiringRule &f0, const FiringRule &f1) {
	return f0.index >= f1.index;
}

EnabledRule::EnabledRule() {
	index = -1;
	stable = false;
	vacuous = true;
}

EnabledRule::~EnabledRule() {
}

string EnabledRule::to_string(const GuardedCommands &base) {
	string result;
	result = arithmetic::Parallel(guardAction).to_string(false, base);
	if (stable)
		result += "->";
	else
		result += "~>";
	result += base.rules[index].action.to_string(false, base);
	return result;
}

bool operator<(EnabledRule i, EnabledRule j) {
	return (i.index < j.index) or
		   (i.index == j.index and i.history < j.history);
}

bool operator>(EnabledRule i, EnabledRule j) {
	return (i.index > j.index) or
		   (i.index == j.index and i.history > j.history);
}

bool operator<=(EnabledRule i, EnabledRule j) {
	return (i.index < j.index) or
		   (i.index == j.index and i.history <= j.history);
}

bool operator>=(EnabledRule i, EnabledRule j) {
	return (i.index > j.index) or
		   (i.index == j.index and i.history >= j.history);
}

bool operator==(EnabledRule i, EnabledRule j) {
	return (i.index == j.index and i.history == j.history);
}

bool operator!=(EnabledRule i, EnabledRule j) {
	return (i.index != j.index or i.history != j.history);
}

Instability::Instability() {
}

Instability::Instability(const EnabledRule &cause) : EnabledRule(cause) {
}

Instability::~Instability() {
}

string Instability::to_string(const GuardedCommands &base)
{
	string result = "unstable rule " + EnabledRule::to_string(base);

	if (history.size() > 0)
	{
		result += " cause: {";

		for (int j = 0; j < (int)history.size(); j++)
		{
			if (j != 0)
				result += "; ";

			result += history[j].to_string(base);
		}
		result += "}";
	}
	return result;
}

Interference::Interference() {
}

Interference::Interference(const FiringRule &first, const FiringRule &second) {
	if (first < second) {
		this->first = first;
		this->second = second;
	} else {
		this->first = second;
		this->second = first;
	}
}

Interference::~Interference() {
}

string Interference::to_string(const GuardedCommands &base) {
	return "interfering rules " + first.to_string(base) + " and " + second.to_string(base);
}

Mutex::Mutex() {
}

Mutex::Mutex(const EnabledRule &first, const EnabledRule &second) {
	if (first < second) {
		this->first = first;
		this->second = second;
	} else {
		this->first = second;
		this->second = first;
	}
}

Mutex::~Mutex() {
}

string Mutex::to_string(const GuardedCommands &base) {
	return "vacuous firings break mutual exclusion for rules " + first.to_string(base) + " and " + second.to_string(base);
}

Simulator::Simulator() {
	base = nullptr;
}

Simulator::Simulator(const GuardedCommands *base) {
	this->base = base;
	if (base != nullptr) {
		for (int i = 0; i < (int)base->vars.size(); i++) {
			global.set(i, -1);
			encoding.set(i, -1);
		}
	}
}

Simulator::~Simulator() {
}

int Simulator::enabled() {
	if (base == nullptr) {
		return 0;
	}

	vector<EnabledRule> preload;

	for (int i = 0; i < (int)base->rules.size(); i++) {
		EnabledRule t;
		t.index = i;
		bool previouslyEnabled = false;
		for (int j = 0; j < (int)loaded.size() and not previouslyEnabled; j++) {
			if (loaded[j].index == t.index) {
				t.history = loaded[j].history;
				previouslyEnabled = true;
			}
		}


		//cout << "evaluating guard " << encoding << " " << global << " " << guard << endl;
		// Now we check to see if the current state passes the guard
		int isReady = arithmetic::passesGuard(encoding, global, base->rules[t.index].guard, &t.guardAction);
		//cout << "found " << isReady << " " << preload[i].guard_action << endl;

		if (isReady < 0 and previouslyEnabled) {
			isReady = 0;
		}

		//cout << "evaluating local action " << base->transitions[preload[i].index].action << " " << encoding << " " << preload[i].guard_action << endl;
		t.localAction = base->rules[t.index].action.evaluate(encoding & t.guardAction);
		t.remoteAction = t.localAction.remote(base->remoteGroups());

		//cout << "found " << t.local_action << endl;

		t.stable = (isReady > 0);
		//cout << "checking vacuous " << global << " " << t.local_action << " " << t.remote_action << " " << t.stable << endl;
		t.vacuous = arithmetic::vacuousAssign(global, t.remoteAction, t.stable);
		//cout << "found " << t.vacuous << endl;
		t.stable = t.stable or t.vacuous;

		t.mutex = arithmetic::passesConstraint(localAssign(global, t.remoteAction, t.stable), base->mutex);

		if (isReady >= 0 and not t.vacuous and not t.mutex.empty()) {
			preload.push_back(t);
		}
	}

	loaded = preload;
	ready.clear();

	for (int i = 0; i < (int)loaded.size(); i++) {
		if (not loaded[i].vacuous) {
			for (int j = 0; j < (int)loaded[i].mutex.size(); j++) {
				ready.push_back(pair<int, int>(i, loaded[i].mutex[j]));
			}
		}
	}

	if (last.index.index >= 0) {
		for (int i = 0; i < (int)loaded.size(); i++) {
			loaded[i].history.push_back(last);
		}
	}

	/*for (int i = 0; i < (int)loaded.size(); i++)
	{
		cout << "\t\tLoaded " << i << ":" << loaded[i].index << " " << (loaded[i].stable ? "stable" : "unstable") << " " << (loaded[i].vacuous ? "vacuous" : "nonvacuous") << " " << loaded[i].guardAction.to_string(false, *base) << " -> " << base->rules[loaded[i].index].localAction.to_string(false, *base) << endl;
		for (int j = 0; j < (int)loaded[i].history.size(); j++)
			cout << "\t\t\t" << base->rules[loaded[i].history[j].index].guard.to_string(false, *base) << " -> " << loaded[i].history[j].localAction[loaded[i].history[j].index.term].to_string(false, *base) << endl;
	}*/

	return ready.size();
}

arithmetic::State Simulator::fire(int index) {
	if (base == nullptr or index < 0 or index >= (int)ready.size()) {
		return arithmetic::State();
	}

	EnabledRule t = loaded[ready[index].first];
	int term = ready[index].second;

	loaded.erase(loaded.begin() + ready[index].first);

	ready.clear();

	if (!t.stable)
	{
		Instability err(t);
		vector<Instability>::iterator loc = lower_bound(instabilityErrors.begin(), instabilityErrors.end(), err);
		if (loc == instabilityErrors.end() or *loc != err)
		{
			instabilityErrors.insert(loc, err);
			warning("", err.to_string(*base), __FILE__, __LINE__);
		}
	}

	// Check for interfering transitions. Interfering transitions are the active transitions that have fired since this
	// active transition was enabled.
	arithmetic::State localAction = t.localAction.states[term];
	arithmetic::State remoteAction = t.remoteAction.states[term];
	for (int j = 0; j < (int)t.history.size(); j++) {
		if (arithmetic::areInterfering(t.remoteAction[term], t.history[j].localAction[t.history[j].index.term])) {
			Interference err(FiringRule(TermIndex(t.index, term), t.localAction, t.remoteAction), t.history[j]);
			vector<Interference>::iterator loc = lower_bound(interferenceErrors.begin(), interferenceErrors.end(), err);
			if (loc == interferenceErrors.end() or *loc != err) {
				interferenceErrors.insert(loc, err);
				error("", err.to_string(*base), __FILE__, __LINE__);
			}
		}

		localAction = arithmetic::interfere(localAction, t.history[j].remoteAction[t.history[j].index.term]);
		remoteAction = arithmetic::interfere(remoteAction, t.history[j].remoteAction[t.history[j].index.term]);
	}

	// Update the state
	if (t.stable) {
		global &= t.guardAction;
		encoding &= t.guardAction;
	}

	global = arithmetic::localAssign(global, remoteAction, t.stable);
	encoding = arithmetic::remoteAssign(localAssign(encoding, localAction, t.stable), global, true);

	for (int i = (int)loaded.size()-1; i >= 0; i--) {
		if (arithmetic::passesConstraint(arithmetic::Region({global}), base->rules[loaded[i].index].assume).empty()
			or (arithmetic::passesConstraint(localAssign(global, loaded[i].remoteAction, true), base->rules[t.index].assume).empty() and not loaded[i].stable)) {
			loaded.erase(loaded.begin() + i);
		}
	}

	last = FiringRule(TermIndex(t.index, term), t.localAction, t.remoteAction);

	return localAction;
}

void Simulator::reset() {
	for (int i = 0; i < (int)base->vars.size(); i++) {
		if (base->vars[i].name == "Reset") {
			global.set(i, 1);
			encoding.set(i, 1);
		} else if (base->vars[i].name == "_Reset") {
			global.set(i, 0);
			encoding.set(i, 0);
		} else {
			global.set(i, -1);
			encoding.set(i, -1);
		}
	}
	loaded.clear();
	ready.clear();
	instabilityErrors.clear();
	interferenceErrors.clear();
	mutexErrors.clear();
	last = FiringRule();
}

void Simulator::wait() {
	vector<vector<int> > groups = base->remoteGroups();
	encoding = encoding.remote(groups);
	encoding = global.remote(groups);
}

void Simulator::run() {
	for (int i = 0; i < (int)base->vars.size(); i++) {
		if (base->vars[i].name == "Reset") {
			global.set(i, 0);
			encoding.set(i, 0);
		} else if (base->vars[i].name == "_Reset") {
			global.set(i, 1);
			encoding.set(i, 1);
		}
	}
}

}
