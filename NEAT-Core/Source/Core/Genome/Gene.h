#pragma once

class Gene {
public:
	Gene(int innovationNumber) { this->innovationNumber = innovationNumber; };

	Gene() = default;

	int getInnovationNumber() const { return innovationNumber; };
	void setInnovationNumber(int innovationNumber) { this->innovationNumber = innovationNumber; };

protected:
	int innovationNumber;
};