#include "PhysicsWorld.h"

namespace P6 {
	void P6::PhysicsWorld::Update(float time)
	{
		UpdateParticleList();

		for (std::list<Particle*>::iterator p = Particles.begin(); p != Particles.end(); p++)
		{
			(*p)->Update(time);
		}

		GenerateContacts();

		if (Contacts.size() > 0)
			contactResolver.ResolveContacts(Contacts, time);
	}

	void P6::PhysicsWorld::AddParticle(Particle* toAdd)
	{
		Particles.push_back(toAdd);
	}

	void P6::PhysicsWorld::UpdateParticleList()
	{
		Particles.remove_if(
			[](Particle* p)
			{
				return p->IsDestroyed();
			}
		);
	}

	void P6::PhysicsWorld::AddContact(Particle* p1, Particle* p2, float restitution, glm::vec3 contactNormal)
	{
		ParticleContact* newContact = new ParticleContact();
		newContact->particles[0] = p1;
		newContact->particles[1] = p2;
		newContact->restitution = restitution;
		newContact->contactNormal = contactNormal;
		Contacts.push_back(newContact);
	}

	void PhysicsWorld::GenerateContacts()
	{
		Contacts.clear();
		for (std::list<ParticleLink*>::iterator l = Links.begin(); l != Links.end(); l++)
		{
			ParticleContact* contact = (*l)->Getcontact();
			if (contact != nullptr)
				Contacts.push_back(contact);
		}
	}
}