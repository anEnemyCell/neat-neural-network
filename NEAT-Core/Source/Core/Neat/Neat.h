#pragma once

#include <unordered_map>
#include <Core/Genome/Genome.h>
#include <Core/DataStructures/RandomHashSet.h>
//inc species, client

class Neat {
public:
	Neat(int inputSize, int outputSize, int clients);

	void reset(int inputSize, int outputSize, int clients);

	Genome emptyGenome();

	NodeGene* getNode();
	NodeGene* getNode(int id);

private:
	std::unordered_map<ConnectionGene, ConnectionGene> m_allConnections;
	RandomHashSet<NodeGene> m_allNodes;

	int m_inputSize;
	int m_outputSize;
	int m_maxClients;
};