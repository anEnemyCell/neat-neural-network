#pragma once

#include <Core/DataStructures/RandomHashSet.h>
#include "NodeGene.h"
#include "ConnectionGene.h"

class Neat;

class Genome {
public:
	Genome(Neat* neat) : m_neat(neat) {}

	double distance(Genome g2);
	static Genome crossover(const Genome& g1, const Genome& g2);
	void mutate();

	RandomHashSet<ConnectionGene>& getConnections() { return m_connections; }
	RandomHashSet<NodeGene>& getNodes() { return m_nodes; }

	Neat* getNeat() const { return m_neat; }

private:
	RandomHashSet<ConnectionGene> m_connections;
	RandomHashSet<NodeGene> m_nodes;

	Neat* m_neat;
};