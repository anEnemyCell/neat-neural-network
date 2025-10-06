#pragma once

class Gene {
public:
    Gene(int innovation_number) : innovation_number(innovation_number) {}
    Gene() : innovation_number(0) {}

    int getInnovationNumber() const { return innovation_number; }
    void setInnovationNumber(int innovation_number) { this->innovation_number = innovation_number; }

protected:
    int innovation_number;
};