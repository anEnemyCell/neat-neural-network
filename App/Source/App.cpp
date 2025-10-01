#include "Core/Neat/Neat.h"

#include <iostream>

int main()
{
	Neat neat(3, 1, 10);

	Genome genome = neat.emptyGenome();
	std::cout << genome.getNodes().size() << std::endl;
}