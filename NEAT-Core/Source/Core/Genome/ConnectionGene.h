#pragma once

#include "NodeGene.h"
#include <Core/Common/Constants.h>

class ConnectionGene {
public:
	ConnectionGene(NodeGene* from, NodeGene* to) : m_from(from), m_to(to) {}

	NodeGene* getFrom() const { return m_from; }
	void setFrom(NodeGene* from) { m_from = from; }
	NodeGene* getTo() const { return m_to; }
	void setTo(NodeGene* to) { m_to = to; }
	double getWeight() const { return m_weight; }
	void setWeight(double weight) { m_weight = weight; }
	bool isEnabled() const { return m_enabled; }
	void setEnabled(bool enabled) { m_enabled = enabled; }

	bool operator==(const ConnectionGene& other) const {
		return this->m_from == other.m_from && this->m_to == other.m_to;
	}

	int hashCode() const {
		return m_from->getInnovationNumber() * MAX_NODES + m_to->getInnovationNumber();
	}

private:
	NodeGene* m_from;
	NodeGene* m_to;

	double m_weight = 0.0;
	bool m_enabled = true;
};