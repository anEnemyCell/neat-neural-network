#include "Neat.h"

Neat::Neat(int inputSize, int outputSize, int clients)
{
	this->reset(inputSize, outputSize, clients);
}

void Neat::reset(int inputSize, int outputSize, int clients)
{
	m_inputSize = inputSize;
	m_outputSize = outputSize;
	m_maxClients = clients;

	m_allConnections.clear();
	m_allNodes.clear();

	for (int i = 0; i < m_inputSize; i++)
	{
		NodeGene* node = getNode();
		node->setX(0.1);
		node->setY((i + 1) / (double)(m_inputSize + 1));
	}

	for (int i = 0; i < m_outputSize; i++)
	{
		NodeGene* node = getNode();
		node->setX(0.9);
		node->setY((i + 1) / (double)(m_outputSize + 1));
	}
}

Genome Neat::emptyGenome()
{
	Genome genome(this);
	for (int i = 0; i < m_inputSize + m_outputSize; i++) {
		genome.getNodes().add(*getNode(i + 1));
	}
	return genome;
}

NodeGene* Neat::getNode()
{
	NodeGene* node = new NodeGene(m_allNodes.size() + 1);
	m_allNodes.add(*node);
	return node;
}

NodeGene* Neat::getNode(int id)
{
	if (id <= m_allNodes.size()) return &m_allNodes.get(id - 1);
	return getNode();
}

