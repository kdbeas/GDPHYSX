#pragma once

#include <list>
#include "particle.h"
#include <vector>
#include "ParticleContact.h"
#include "ContactResolver.h"
#include "ParticleLink.h"

namespace P6
{ 
	class PhysicsWorld
	{
	public:
		std::list<Particle*> Particles;

		void AddParticle(Particle* toAdd);
		void Update(float time);

		std::vector<ParticleContact*> Contacts;
		void AddContact(Particle* p1, Particle* p2, float restitution, glm::vec3 contactNormal);

		std::list<ParticleLink*> Links;
	private:
		void UpdateParticleList();

	protected:
		ContactResolver contactResolver = ContactResolver(20);
		void GenerateContacts();
	};
}