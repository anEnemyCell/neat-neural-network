#pragma once

#include "Gene.h"

class NodeGene : public Gene {
public:
    NodeGene(int innovationNumber) : Gene(innovationNumber), m_x(0), m_y(0) {};

	double getX() const { return m_x; }
	void setX(double x) { m_x = x; }
	double getY() const { return m_y; }
	void setY(double y) { m_y = y; }

	int hashCode() const { return innovationNumber; }

	bool operator==(const NodeGene& other) const { return this->innovationNumber == other.innovationNumber; }
private:
    double m_x, m_y;
};