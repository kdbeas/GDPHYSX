#pragma once

#include "particle.h"
#include <vector>
#include "ParticleContact.h"

namespace P6
{
	class ContactResolver
	{
	public:
		unsigned max_iteration;
		ContactResolver(unsigned max_iteration) : max_iteration(max_iteration) {}
		void ResolveContacts(std::vector<ParticleContact*> contacts, float deltaTime);

	protected:
		unsigned current_iteration = 0;

	};
}