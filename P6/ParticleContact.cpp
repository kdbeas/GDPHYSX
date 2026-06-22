#include "ParticleContact.h"

namespace P6
{
	void ParticleContact::ResolveVelocity(float time)
	{
		float separatingSpeed = GetSeparatingSpeed();
		if (separatingSpeed > 0)
		{
			return;
		}
		float newSS = -restitution * separatingSpeed;
		float deltaSpeed = newSS - separatingSpeed;
		float totalMass = (float)1 / particles[0]->mass;
		if (particles[1]) totalMass += (float)1 / particles[1]->mass;

		if (totalMass <= 0)
		{
			return;
		}

		float impulse_mag = deltaSpeed / totalMass;
		glm::vec3 Impulse = contactNormal * impulse_mag;

		glm::vec3 V_a = Impulse * ((float)1 / particles[0]->mass);
		particles[0]->Velocity += V_a;
		if (particles[1])
		{
			glm::vec3 V_b = Impulse * ((float)-1 / particles[1]->mass);
			particles[1]->Velocity -= V_b;
		}
	}

	void ParticleContact::Resolve(float time)
	{
		ResolveVelocity(time);
	}

	float ParticleContact::GetSeparatingSpeed()
	{
		glm::vec3 relativeVelocity = particles[0]->Velocity;
		if (particles[1])
			relativeVelocity -= particles[1]->Velocity;

		return glm::dot(relativeVelocity, contactNormal);
	}
}