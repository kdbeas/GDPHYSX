
#include "ContactResolver.h"

namespace P6
{
	void ContactResolver::ResolveContacts(std::vector<ParticleContact*> contacts, float deltaTime)
	{
		for (auto c : contacts)
		{
			if (c)
				c->Resolve(deltaTime);
		}
	}
}

