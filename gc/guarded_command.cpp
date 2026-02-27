#include "guarded_command.h"
#include "expression.h"

namespace gc {

GuardedCommand::GuardedCommand() {
	assume = arithmetic::Expression::vdd();
	guard = arithmetic::Expression::vdd();
}

GuardedCommand::GuardedCommand(arithmetic::Expression guard, arithmetic::Choice action, arithmetic::Expression assume) {
	this->guard = guard;
	this->action = action;
	this->assume = assume;
}

GuardedCommand::GuardedCommand(arithmetic::Choice action, arithmetic::Expression assume) {
	this->guard = arithmetic::Expression::vdd();
	this->action = action;
	this->assume = assume;
}

GuardedCommand::~GuardedCommand() {
}

GuardedCommands::GuardedCommands() {
	mutex = arithmetic::Expression::vdd();
}

GuardedCommands::~GuardedCommands() {
}

Variable::Variable() {
	region = 0;
}

Variable::Variable(string name, int region) {
	this->name = name;
	this->region = region;
}

Variable::~Variable() {}

/**
 * @brief Find or create a net with the given name and region
 * 
 * First tries to find an exact match for the net. If not found and define is true
 * or vars with the same name exist in other regions, creates a new net and connects
 * it to other vars with the same name.
 * 
 * @param name The name of the net to find or create
 * @param region The region for the net
 * @param define Whether to create the net if not found
 * @return The index of the found or created net, or -1 if not found and not created
 */
int GuardedCommands::netIndex(string name, bool define) {
	int region = 0;
	size_t tic = name.rfind('\'');
	if (tic != string::npos) {
		region = std::stoi(name.substr(tic+1));
		name = name.substr(0, tic);
	}

	vector<int> remote;
	// First try to find the exact net
	for (int i = 0; i < (int)vars.size(); i++) {
		if (vars[i].name == name) {
			remote.push_back(i);
			if (vars[i].region == region) {
				return i;
			}
		}
	}

	// If not found but define is true or we found vars with the same
	// name, create a new net and connect it to the other vars with the
	// same name
	if (define or not remote.empty()) {
		int uid = create(Variable(name, region));
		for (int i = 0; i < (int)remote.size(); i++) {
			connectRemote(uid, remote[i]);
		}
		return uid;
	}
	return -1;
}

/**
 * @brief Create a new net in the graph
 * 
 * Adds a new net to the graph and initializes its remote connections.
 * If the net is a ghost net, adds it to the ghost_vars list.
 * 
 * @param n The net to create
 * @return The index of the newly created net
 */
int GuardedCommands::create(Variable n) {
	int uid = vars.size();
	vars.push_back(n);
	vars.back().remote.push_back(uid);
	return uid;
}

/**
 * @brief Connect two vars as remote counterparts
 * 
 * Establishes a remote connection between two vars, making them share
 * the same remote list. This is used to connect vars with the same name
 * across different regions.
 * 
 * @param from Index of the first net
 * @param to Index of the second net
 */
void GuardedCommands::connectRemote(int from, int to) {
	vars[from].remote.insert(vars[from].remote.end(), vars[to].remote.begin(), vars[to].remote.end());
	sort(vars[from].remote.begin(), vars[from].remote.end());
	vars[from].remote.erase(unique(vars[from].remote.begin(), vars[from].remote.end()), vars[from].remote.end());
	vars[to].remote = vars[from].remote;
}


/**
 * @brief Find the index of a net with the given name and region
 * 
 * Searches for a net by exact name and region match.
 * 
 * @param name The name of the net to find
 * @param region The region to search in
 * @return The index of the net if found, -1 otherwise
 */
int GuardedCommands::netIndex(string name) const {
	int region = 0;
	size_t tic = name.rfind('\'');
	if (tic != string::npos) {
		region = std::stoi(name.substr(tic+1));
		name = name.substr(0, tic);
	}

	for (int i = 0; i < (int)vars.size(); i++) {
		if (vars[i].name == name and vars[i].region == region) {
			return i;
		}
	}
	return -1;
}

/**
 * @brief Get the name and region of a net by index
 * 
 * @param uid The index of the net
 * @return A pair containing the name and region of the net
 */
string GuardedCommands::netAt(int uid) const {
	if (uid >= (int)vars.size()) {
		return "";
	}
	return vars[uid].name + (vars[uid].region != 0 ?
		"'" + ::to_string(vars[uid].region) : "");
}

int GuardedCommands::netCount() const {
	return (int)vars.size();
}

/**
 * @brief Get all remote net groups
 * 
 * A remote group collects all of the isochronic regions of a net. It is a set of vars that are connected
 * to each other via remote connections. This function identifies all distinct remote groups in the graph.
 * 
 * @return A vector of vectors, where each inner vector contains the indices of vars in one remote group
 */
vector<vector<int> > GuardedCommands::remoteGroups() const {
	vector<vector<int> > groups;

	for (int i = 0; i < (int)vars.size(); i++) {
		bool found = false;
		for (int j = 0; j < (int)groups.size() and not found; j++) {
			found = (find(groups[j].begin(), groups[j].end(), i) != groups[j].end());
		}
		if (not found) {
			groups.push_back(vars[i].remote);
		}
	}

	return groups;
}

TermIndex::TermIndex() {
	index = -1;
	term = -1;
}

TermIndex::TermIndex(int index, int term) {
	this->index = index;
	this->term = term;
}

TermIndex::~TermIndex() {
}

string TermIndex::to_string() const {
	return "T" + ::to_string(index) + "." + ::to_string(term);
}

bool operator<(TermIndex i, TermIndex j) {
	return (i.index < j.index) ||
		   (i.index == j.index && i.term < j.term);
}

bool operator>(TermIndex i, TermIndex j) {
	return (i.index > j.index) ||
		   (i.index == j.index && i.term > j.term);
}

bool operator<=(TermIndex i, TermIndex j) {
	return (i.index < j.index) ||
		   (i.index == j.index && i.term <= j.term);
}

bool operator>=(TermIndex i, TermIndex j) {
	return (i.index > j.index) ||
		   (i.index == j.index && i.term >= j.term);
}

bool operator==(TermIndex i, TermIndex j) {
	return (i.index == j.index && i.term == j.term);
}

bool operator!=(TermIndex i, TermIndex j) {
	return (i.index != j.index || i.term != j.term);
}

}
