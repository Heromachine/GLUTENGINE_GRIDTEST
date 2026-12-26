#ifndef PARTICLES_H
#define PARTICLES_H
#include <vector>
#include <cmath>
#include <cstdlib>

struct Particle
{
	float x, y, vx, vy;   // position, and movement per tick
	float size;
	float r, g, b;
	int life, lifeAtStart; // ticks
};

// Short-lived sparks and rock chips. Only for looks: they never hit anything.
class Particles
{
private:
	std::vector<Particle> all;
	static const size_t MOST = 800;

	static float random(float low, float high)
	{
		return low + (high - low) * (rand() / (float)RAND_MAX);
	}
	void add(float x, float y, float speed, float size, int life, float r, float g, float b)
	{
		if (all.size() >= MOST) return;
		float angle = random(0, 6.2831853f), v = speed * random(0.25f, 1);
		Particle p = { x, y, cos(angle) * v, sin(angle) * v, size * random(0.6f, 1), r, g, b, 0, 0 };
		p.life = p.lifeAtStart = (int)(life * random(0.5f, 1)) + 1;
		all.push_back(p);
	}

public:
	void sparks(float x, float y, int count)
	{
		for (int i = 0; i < count; i++)
			add(x, y, 0.45f, 0.45f, 22, 1, random(0.5f, 0.95f), 0.2f);
	}
	// Burning tail behind a comet.
	void trail(float x, float y, float rockSize)
	{
		add(x + random(-0.4f, 0.4f) * rockSize, y + random(0.2f, 0.9f) * rockSize, 0.05f, 0.45f * rockSize, 26, 1, random(0.35f, 0.8f), 0.15f);
	}
	// A rock breaking up: grey chips from all over it, and some fire.
	void burst(float x, float y, float rockSize)
	{
		int count = (int)(8 * rockSize);
		for (int i = 0; i < count; i++)
		{
			float a = random(0, 6.2831853f), d = random(0, rockSize * 0.7f), grey = random(0.35f, 0.7f);
			add(x + cos(a) * d, y + sin(a) * d, 0.12f * rockSize, 0.16f * rockSize, 45, grey, grey * 0.95f, grey * 0.9f);
		}
		for (int i = 0; i < count / 2; i++)
			add(x, y, 0.15f * rockSize, 0.18f * rockSize, 30, 1, random(0.3f, 0.7f), 0.1f);
	}
	void update()
	{
		size_t kept = 0;
		for (size_t i = 0; i < all.size(); i++)
		{
			Particle p = all[i];
			if (--p.life <= 0) continue;
			p.x += p.vx;
			p.y += p.vy;
			p.vx *= 0.96f;
			p.vy *= 0.96f;
			all[kept++] = p;
		}
		all.resize(kept);
	}
	void clear() { all.clear(); }
	const std::vector<Particle> &getAll() const { return all; }
};
#endif
