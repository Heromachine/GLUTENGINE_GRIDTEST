#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H
#include <iostream>
#include <vector>
#include "cButton.h"
#include <map>
#include "cAsteroid.h"
#include "SpaceShip.h"
#include "cManagerAsteroid.h"
#include "cGrid.h"
#include "AStarMissile.h"
#include "cBodyShape.h"
#include "cParticles.h"
#include "cUpgrades.h"


using namespace std; 
// Sizes used for both drawing and collisions, so the two always agree.
const float ROCK_SCALE = 5.0f;
const float SHIP_SCALE = 0.7f;
const float BULLET_RADIUS = 0.6f;

struct Mine { float x, y; int age; };
struct Blast { float x, y, radius; int age; };
const int BLAST_TICKS = 24;

struct SaveGameInfo
{
	float ShipHealth;
	float ShipX;
	float ShipY;
	float ShipZ;
	float EarthHealth;

};

class GameManager
{
private:
	vector <Button> Buttons;
	vector <AStartMissile> ASMClip;

	SpaceShip Ship;
	Grid grid;
	ManagerAsteroid MA;

	string SavedGameFile;

	vector<glm::vec3> rockCorners;
	BodyShape rockShape; // every rock shares one model and one rotation
	vector<glm::vec3> shipCorners;
	BodyShape shipShape;
	Particles particles;

	// This run: everything here starts over with a new game.
	Loadout loadout;
	int kills = 0, level = 1, killsThisLevel = 0;
	int stage = 0;
	float sideNow = 0; // how far the field has widened on each side
	int minesLeft = 3, mineTimer = 0;
	vector<Mine> mines;
	bool laserOn = false;
	int laserTicks = 0;
	map<unsigned int, int> laserHits; // rock ID -> when the laser last hurt it
	vector<Blast> blasts;
	struct Shard { float x, y, sideSpeed; };
	vector<Shard> newShards; // from splitters, added at the end of the tick
	string message;
	int messageTicks = 0;
	vector<int> choices;
	int choice = 0, choiceTicks = 0;

	int Money = 100;
	int EarthHealth = 100; 
	int Waves = 0;
	enum Pages {MAINMENU = 0, LOADGAME = 2, OPTIONS = 3, GAMEPLAY = 1, PAUSE = 4, GAMEOVER = 5, IDLE = 6, LEVELUP = 8, RESUME = 9};

	bool GamePaused = false; 
	bool GameOver = false;
	bool GameActive = true; 
	int currentButton = 0;
	int page = 0;

public:


	GameManager()
	{		
		grid.initLoad("Grid.txt", 3, 0);
		//grid.initSquareGrid(20, 2, 1);
		Ship.init(grid, 4);
		MA.init(grid);
		loadMainMenu();	
	}


	void setBodies(const vector<glm::vec3> &rock, const vector<glm::vec3> &ship)
	{
		rockCorners = rock;
		shipCorners = ship;
		shipShape.build(shipCorners, getShipTurn(), SHIP_SCALE);
	}
	// How the ship is turned: pointing up the screen, then banked and leaning the
	// way it moves. Drawing and collision both use this, so they always match.
	glm::mat3 getShipTurn()
	{
		float t = Ship.getTilt();
		return BodyShape::rotation(-10 * t, glm::vec3(0, 0, 1)) * BodyShape::rotation(35 * t, glm::vec3(0, 1, 0))
			* BodyShape::rotation(90, glm::vec3(1, 0, 0)) * BodyShape::rotation(180, glm::vec3(0, 1, 0));
	}
	const vector<Particle> &getParticles()
	{
		return particles.getAll();
	}
	void setRockRotation(float degrees)
	{
		rockShape.build(rockCorners, BodyShape::rotation(degrees, glm::vec3(0, 1, 1)), ROCK_SCALE);
	}
	int getPage()
	{
		return this->page;
	}
	int getCurrentButton()
	{
		return this->currentButton;
	}
	void resetEarthHealth()
	{
		this->EarthHealth = 100;
		
	}
	bool isGameOver()
	{
		return this->GameOver;
	}
	int getEarthHealth()
	{
		return this->EarthHealth;
	
	}
	void Update()
	{

		switch (page)
		{
			case MAINMENU:
				//ROATES SHIP
				break;

			case GAMEPLAY:
				MA.releaseAstroid();
				MA.projectAsteroid(this->EarthHealth);
				Ship.projectBullets();
				MA.updateHits();
				updateRun();
				particles.update();
				Ship.updateTilt();
				shipShape.build(shipCorners, getShipTurn(), SHIP_SCALE);
				CalShipAsteroidDistance();
				CalBulletAstroidDistance();
				updateLaser();
				addShards();
				updateScore();
				if (page == GAMEPLAY)
					checkLevelUp();
				break;

			case LEVELUP:
				++choiceTicks;
				break;

			default :
				break;
		}
		
		
	}

	void updateASM()
	{
		for (int i = 0; i < this->ASMClip.size(); i++)
		{
			ASMClip.at(i).updateMisslePath(grid, MA, Money);
			if (ASMClip.at(i).isDetonated())
			{

			}
		}	
	}
	void updateScore()
	{
		if (Ship.getHealth() <= 0 || this->EarthHealth <= 0)
		{
		
			setPage(7);
			Action(7);
			
			//GameOver = true;


		}
 
	}
	void LoadGamePlay()
	{
		grid.initLoad("Grid.txt", 3, 0);
		//grid.initSquareGrid(20, 2, 1);
		Ship.init(grid, 4);
		
		MA.init(grid);
		loadMainMenu();	
	}
	void LoadGame(const string& fileName, int game)
	{
		
			ifstream file;
			file.open((fileName).c_str());
			string line;
			std::string::size_type sz;
			if (file.is_open())
			{
				while (file.good())
				{
					getline(file, line);

					if (line == "[WAVE]")
					{
						getline(file, line);
						Waves = (stof(line, &sz));
					}

					if (line == "[EARTH]")
					{
						getline(file, line);
						EarthHealth = (stof(line, &sz));
					}

					
					if (line == "[SHIP]")
					{

						getline(file, line);
						Ship.setPosX(stof(line, &sz));
						getline(file, line);
						Ship.setPosY(stof(line, &sz));
						getline(file, line);
						Ship.setPosZ(stof(line, &sz));
						getline(file, line);
						Ship.setHealth(stof(line, &sz));
					}

					if (line == "[RUN]")
					{
						Loadout l;
						int k, lv, kl, m, gun, gunLevel; // older saves had just one gun
						if (file >> k >> lv >> kl >> m >> gun >> gunLevel >> l.damage >> l.rate >> l.speed >> l.mines
							&& gun >= 0 && gun < GUN_COUNT && gunLevel >= 1 && gunLevel <= TOP_GUN_LEVEL)
						{
							l.guns[gun] = gunLevel;
							kills = k; level = lv; killsThisLevel = kl; minesLeft = m;
							loadout = l;
							startStage(stageForKills(kills));
						}
					}

					if (line == "[GUNS]")
					{
						for (int g = 0; g < GUN_COUNT; g++)
						{
							int gunLevel;
							if (file >> gunLevel) loadout.guns[g] = max(g == RIFLE ? 1 : 0, min(TOP_GUN_LEVEL, gunLevel));
						}
					}

					if (line == "[ASTEROIDS]" || line == "[ROCKS]") // [ROCKS] also stores the kind
					{
						bool hasKind = line == "[ROCKS]";
						int i = 0;
						getline(file, line);
						while (file.good() && line != "[END]")
						{
							++i;
							
							float x = stof(line, &sz);
							getline(file, line);
							float y = stof(line, &sz);
							getline(file, line);
							float z = stof(line, &sz);
							getline(file, line);
							float h = stof(line, &sz);
							int kind = MEDIUM_ROCK;
							if (hasKind)
							{
								getline(file, line);
								kind = stoi(line, &sz);
								if (kind < SMALL_ROCK || kind >= KIND_COUNT) kind = MEDIUM_ROCK;
							}
							MA.addAsteroid(x, y, z, h, (AsteroidKind)kind);
							getline(file, line);
						}

					}
				}
			}
			else
			{
				cout << "ERROR: FILE NOT OPEN" << endl; 
			}

			MA.printMaxAstroids();
	}

	void SaveGame()
	{

		ofstream myfile; 
		myfile.open("./res/saves/SavedGame.gs");
		{
			myfile << "[WAVE]" << endl; 
			myfile << Waves << endl;
			myfile << "[END]" << endl;

			myfile << "[EARTH]" << endl;
			myfile << EarthHealth << endl;
			myfile << "[END]" << endl;

			myfile << "[SHIP]" << endl;
			myfile << Ship.getPosX()<<endl;
			myfile << Ship.getPosY() << endl;
			myfile << Ship.getPosZ() << endl;
			myfile << Ship.getHealth() << endl;
			myfile << "[END]" << endl;

			myfile << "[RUN]" << endl;
			myfile << kills << " " << level << " " << killsThisLevel << " " << minesLeft << " " << RIFLE << " " << 1 << " "
				<< loadout.damage << " " << loadout.rate << " " << loadout.speed << " " << loadout.mines << endl;
			myfile << "[END]" << endl;

			myfile << "[GUNS]" << endl;
			for (int g = 0; g < GUN_COUNT; g++) myfile << loadout.guns[g] << " ";
			myfile << endl << "[END]" << endl;

			myfile << "[ROCKS]"<<endl;
			for (int i = 0; i < MA.getClusterSize(); i++)
			{
				if (!MA.GetAsteroid(i).isActive()) continue; // already shot
				myfile << MA.GetAsteroid(i).getPosX() << endl;
				myfile << MA.GetAsteroid(i).getPosY()<< endl;
				myfile << MA.GetAsteroid(i).getPosZ()<< endl;
				myfile << MA.GetAsteroid(i).getHealth() << endl;
				myfile << MA.GetAsteroid(i).getKind() << endl;
			}
			myfile << "[END]" << endl;
		}	
	}

	
	void Action(int action)
	{
		cout << "\nACTION: " << action;

		switch (action)
		{
			case 0: // Start Page
				loadMainMenu();
				break; 
			case 1:
				MA.resetAstroids();
				MA.clearCluster();
				particles.clear();
				resetRun();
				this->EarthHealth = 100;
				Ship.setHealth(20);
				Ship.setHitSum(0);
				GameOver = false;
				break;
			case 2:
				LoadGame("./res/saves/SavedGame.gs", 0);
				break;
			case 3:
				ExitGame();
				break;
			case 4: //In Game Menu
				loadInGameMenu();
				
				break;
			case 5://Controlls page
				loadControllsMenu();
				break; 
			case 6: // the only exit that saves: leaving a round from the pause menu
				SaveGame();
				ExitGame();
				break;
			case RESUME: // back to the same round
				setPage(GAMEPLAY);
				break;
			case 7://GAME OVER
				LoadGameOver();
				break; 
		
		}
 		cout << "\nPAGE: " << page<<endl;

	}
	void ExitGame()
	{
		exit(0);	
	}
	void moveHighlight(vector<Button> &bttns, int by)
	{
		bttns.at(currentButton).setHighlighted(false);
		currentButton = (currentButton + by + bttns.size()) % bttns.size();
		bttns.at(currentButton).setHighlighted(true);
	}
	void HighlightDown(vector<Button> &bttns)
	{
		moveHighlight(bttns, 1);
	}
	void HighlightUp(vector<Button> &bttns)
	{
		moveHighlight(bttns, -1);
	}
	void ClearButtons()
	{
		Buttons.clear();
		currentButton = 0; // menus differ in length, so always start at the top
	}
	// The name is what the player sees; drawMenuButtons decides where it goes.
	void addButton(const string &name, int action)
	{
		Button b;
		b.setName(name);
		b.setAction(action);
		b.setHighlighted(Buttons.empty());
		Buttons.push_back(b);
	}
	void loadMainMenu()
	{
		ClearButtons();
		addButton("PLAY", 1);
		addButton("LOAD", 2);
		addButton("EXIT", 3);
	}
	void loadInGameMenu()
	{
		ClearButtons();
		addButton("CONTINUE", RESUME);
		addButton("CONTROLS", 5);
		addButton("EXIT", 6);
	}
	void loadControllsMenu()
	{
		ClearButtons();
		addButton("CONTINUE", RESUME);
		addButton("BACK", 4);
	}
	void LoadGameOver()
	{
		ClearButtons();
		addButton("TRY AGAIN", 1);
		addButton("EXIT", 3); // leaves the save alone: this round is lost
	}

	
	void CalShipAsteroidDistance()
	{
		glm::vec2 shipAt(Ship.getPosX(), Ship.getPosY());
		for (int a = 0; a < MA.getClusterSize(); a++)
		{
			Asteroid &rock = MA.GetAsteroid(a);
			if (rock.isActive() && rockShape.touches(glm::vec2(rock.getPosX(), rock.getPosY()), rock.getSize(), shipShape, shipAt))
			{
				float hs = rock.getRadius() * .3;
				Ship.setHitSum(Ship.getHitSum() + hs);
				Ship.reduceHealth(hs);
				particles.sparks(shipAt.x, shipAt.y, 2);
				if (Ship.getHealth() <= 0)
					Ship.setActive(false);
			}
		}
	}
	// ---------------------------------------------------------------- the run
	void resetRun()
	{
		loadout = Loadout();
		kills = killsThisLevel = 0;
		level = 1;
		minesLeft = loadout.mineLimit();
		mineTimer = 0;
		mines.clear();
		blasts.clear();
		newShards.clear();
		laserOn = false;
		laserHits.clear();
		Ship.getClip().clear();
		Ship.resetTilt();
		messageTicks = 0;
		startStage(0);
	}
	// Jump straight to a stage, with no message or slow widening.
	void startStage(int s)
	{
		stage = s;
		MA.setStage(s);
		sideNow = (fieldWidth(s) - START_WIDTH) / 2;
		Ship.setSpeedScale(loadout.speedScale());
		applySides();
	}
	void applySides()
	{
		Ship.setSides(-sideNow, START_WIDTH + sideNow);
		MA.setSides(-sideNow, START_WIDTH + sideNow);
	}
	void updateRun()
	{
		float target = (fieldWidth(stage) - START_WIDTH) / 2;
		if (sideNow < target)
		{
			sideNow = min(target, sideNow + 0.05f);
			applySides();
		}
		if (messageTicks > 0) --messageTicks;
		for (int a = 0; a < MA.getClusterSize(); a++)
			if (MA.GetAsteroid(a).getKind() == COMET && MA.GetAsteroid(a).isActive())
				particles.trail(MA.getAsteroidPosX(a), MA.getAsteroidPosY(a), MA.GetAsteroid(a).getSize() * ROCK_SCALE);

		if (minesLeft < loadout.mineLimit() && ++mineTimer >= MINE_RECHARGE)
		{
			mineTimer = 0;
			++minesLeft;
		}
		for (int i = mines.size() - 1; i >= 0; i--)
		{
			++mines[i].age;
			for (int a = 0; a < MA.getClusterSize(); a++)
				if (MA.GetAsteroid(a).isActive() && circleTouches(a, mines[i].x, mines[i].y, 1.2f))
				{
					Mine m = mines[i];
					mines.erase(mines.begin() + i);
					explode(m.x, m.y);
					break;
				}
		}
		for (int i = blasts.size() - 1; i >= 0; i--)
			if (++blasts[i].age >= BLAST_TICKS)
				blasts.erase(blasts.begin() + i);
	}
	void dropMine()
	{
		if (page != GAMEPLAY || minesLeft <= 0) return;
		--minesLeft;
		Mine m = { Ship.getPosX(), Ship.getPosY(), 0 };
		mines.push_back(m);
	}
	void explode(float x, float y)
	{
		Blast b = { x, y, loadout.blastRadius(), 0 };
		blasts.push_back(b);
		particles.sparks(x, y, 40);
		for (int a = 0; a < MA.getClusterSize(); a++)
			if (MA.GetAsteroid(a).isActive() && circleTouches(a, x, y, b.radius))
				damageRock(a, MINE_DAMAGE);
	}
	void addShards()
	{
		for (size_t i = 0; i < newShards.size(); i++)
		{
			const Shard &s = newShards[i];
			MA.addAsteroid(s.x, s.y, 0, rockStats(SHARD).health * rockToughness(stage), SHARD);
			MA.GetAsteroid(MA.getClusterSize() - 1).setSideSpeed(s.sideSpeed);
		}
		newShards.clear();
	}
	bool circleTouches(int a, float x, float y, float radius)
	{
		return pathTouches(a, glm::vec2(x, y), glm::vec2(x, y), radius);
	}
	bool pathTouches(int a, glm::vec2 from, glm::vec2 to, float radius)
	{
		Asteroid &rock = MA.GetAsteroid(a);
		return rockShape.touchesPath(glm::vec2(rock.getPosX(), rock.getPosY()), rock.getSize(), from, to, radius);
	}
	void damageRock(int a, float damage)
	{
		MA.hitAsteroid(a, damage);
		Asteroid &rock = MA.GetAsteroid(a);
		if (rock.isActive()) return;

		particles.burst(rock.getPosX(), rock.getPosY(), rock.getSize() * ROCK_SCALE);
		if (rock.getKind() == SPLITTER)
		{
			// Fan them out evenly, from hard left to hard right. They wait until
			// the tick is over, so the shot that made them can't hit them too.
			int n = shardCount(stage);
			for (int i = 0; i < n; i++)
			{
				float side = 2.0f * i / (n - 1) - 1;
				Shard s = { rock.getPosX() + side * 3, rock.getPosY(), side * 0.32f + (rand() % 9 - 4) * 0.01f };
				newShards.push_back(s);
			}
		}
		if (rock.getKind() == SHARD) return; // no kills for shards: the splitter counted

		++kills;
		++killsThisLevel;
		if (stageForKills(kills) > stage)
		{
			int before = stage;
			stage = stageForKills(kills);
			MA.setStage(stage);
			if (fieldWidth(stage) > fieldWidth(before)) message = "WIDER FIELD - MORE ROCKS";
			else if (waveSize(stage) > waveSize(before)) message = "MORE ROCKS";
			else message = "FASTER ROCKS";
			if (cometChance(before) == 0 && cometChance(stage) > 0) message = "COMETS INCOMING!";
			else if (splitterChance(before) == 0 && splitterChance(stage) > 0) message = "SPLITTERS INCOMING!";
			messageTicks = 150;
		}
	}

	// ---------------------------------------------------------------- guns
	int getFireDelay(int gun)
	{
		return loadout.fireDelay(gun == MACHINE ? loadout.mainGun() : gun);
	}
	// The A button always works: it's the rifle until the machine gun turns up.
	bool canFire(int gun)
	{
		if (gun == MACHINE || loadout.has(gun)) return true;
		message = string("NO ") + gunName(gun) + " YET";
		messageTicks = 60;
		return false;
	}
	void addShot(int gun, float degrees, float speed, float damage)
	{
		Bullet b(1);
		float a = degrees * 3.14159265f / 180;
		b.setPosX(Ship.getPosX());
		b.setPosY(Ship.getPosY());
		b.vx = sin(a) * speed;
		b.vy = cos(a) * speed;
		b.damage = damage * loadout.damageScale();
		b.homing = gun == HOMING;
		Ship.addBullet(b);
	}
	void fireGun(int gun)
	{
		if (gun == MACHINE) gun = loadout.mainGun();
		int l = loadout.guns[gun];
		switch (gun)
		{
		case SPREAD: // 3, 5, then 7 shots
			for (int i = -l; i <= l; i++) addShot(gun, i * 9.0f, 2, 50);
			break;
		case MACHINE:
			addShot(gun, (rand() % 7) - 3.0f, 2, 50);
			break;
		case HOMING: // 1, 2, then 3 missiles
			for (int i = 0; i < l; i++) addShot(gun, (i - (l - 1) / 2.0f) * 35, 1.3f, 50);
			break;
		case RIFLE:
			addShot(gun, 0, 2, 50);
		}
	}
	// The laser is a solid line from the ship's nose to the top of the field, on
	// for as long as its button is held.
	void setLaser(bool on)
	{
		laserOn = on && loadout.has(LASER);
	}
	bool isLaserOn() { return laserOn; }
	float getLaserBottom() { return Ship.getPosY() + 1.5f; }
	float getLaserTop() { return Ship.getHighestY() + 5; }
	// It goes through every rock. Each rock it touches is hurt at once, then
	// again every few ticks, so sweeping it across a wave hits all of them.
	void updateLaser()
	{
		++laserTicks;
		if (!laserOn) return;
		float r = loadout.laserReach(), x = Ship.getPosX();
		int delay = loadout.fireDelay(LASER);
		for (map<unsigned int, int>::iterator i = laserHits.begin(); i != laserHits.end();)
			laserTicks - i->second >= delay ? laserHits.erase(i++) : ++i;
		// The path has round ends, so start it one radius up.
		glm::vec2 from(x, getLaserBottom() + r), to(x, max(getLaserBottom() + r, getLaserTop()));
		for (int a = 0; a < MA.getClusterSize(); a++)
		{
			Asteroid &rock = MA.GetAsteroid(a);
			if (!rock.isActive() || laserHits.count(rock.getID()) || !pathTouches(a, from, to, r)) continue;
			laserHits[rock.getID()] = laserTicks;
			float side = max(-r, min(r, rock.getPosX() - x));
			particles.sparks(x + side, max(from.y, rock.getPosY() - rock.getSize() * ROCK_SCALE * 0.7f), 8);
			damageRock(a, 50 * loadout.damageScale());
		}
	}
	// Turn a homing shot a little toward the nearest rock.
	void steer(Bullet &b)
	{
		int nearest = -1;
		float best = 1e9f;
		for (int a = 0; a < MA.getClusterSize(); a++)
		{
			float dx = MA.getAsteroidPosX(a) - b.getPosX(), dy = MA.getAsteroidPosY(a) - b.getPosY();
			if (MA.GetAsteroid(a).isActive() && dx * dx + dy * dy < best) { best = dx * dx + dy * dy; nearest = a; }
		}
		if (nearest < 0) return;
		float speed = sqrt(b.vx * b.vx + b.vy * b.vy), now = atan2(b.vy, b.vx);
		float want = atan2(MA.getAsteroidPosY(nearest) - b.getPosY(), MA.getAsteroidPosX(nearest) - b.getPosX());
		float turn = remainder(want - now, 6.2831853f);
		now += max(-0.12f, min(0.12f, turn));
		b.vx = cos(now) * speed;
		b.vy = sin(now) * speed;
	}
	void CalBulletAstroidDistance()
	{
		for (int i = Ship.getClipSize() - 1; i >= 0; i--)
		{
			Bullet &b = Ship.GetBullet(i);
			glm::vec2 to(b.getPosX(), b.getPosY()), step(b.vx, b.vy);
			glm::vec2 from = to - step;

			// Check the whole path since last tick, so no shot jumps through a
			// rock. The rock moved as well, so add its step to the path.
			int first = -1;
			float firstAt = 2;
			for (int a = 0; a < MA.getClusterSize(); a++)
			{
				Asteroid &rock = MA.GetAsteroid(a);
				if (!rock.isActive() || !pathTouches(a, from - glm::vec2(0, MA.getFallSpeed(a)), to, BULLET_RADIUS))
					continue;

				// How far along the path did it touch?
				float t = 0;
				glm::vec2 spot = from;
				while (t < 1 && !circleTouches(a, spot.x, spot.y, BULLET_RADIUS))
				{
					t += 0.125f;
					spot = from + (to - from) * t;
				}
				if (t < firstAt)
				{
					first = a;
					firstAt = t;
				}
			}
			if (first >= 0) // ordinary shots stop at the first rock they reach
			{
				glm::vec2 spot = from + (to - from) * min(firstAt, 1.0f);
				particles.sparks(spot.x, spot.y, 12);
				damageRock(first, b.damage);
				Ship.eraseBullet(i);
			}
			else if (b.homing)
				steer(b);
		}
	}

	// ---------------------------------------------------------------- level-ups
	void checkLevelUp()
	{
		if (killsThisLevel < killsForLevel(level)) return;
		killsThisLevel -= killsForLevel(level);
		++level;

		vector<int> guns, other;
		for (int g = SPREAD; g < GUN_COUNT; g++)
			if (loadout.guns[g] < TOP_GUN_LEVEL)
				guns.push_back(g - SPREAD + GET_SPREAD);
		other.push_back(MORE_DAMAGE);
		if (loadout.rate < 5) other.push_back(MORE_RATE);
		if (loadout.mines < 5) other.push_back(MORE_MINES);
		if (loadout.speed < 3) other.push_back(MORE_SPEED);
		if (Ship.getHealth() < 20) other.push_back(FIX_SHIP);
		if (EarthHealth < 100) other.push_back(FIX_EARTH);
		shuffleList(guns);
		shuffleList(other);

		// Two guns the first time, one after that. The rest are boosts, or more
		// guns if the boosts have run out.
		size_t gunCards = onlyRifle() ? 2 : 1;
		choices.clear();
		while (choices.size() < gunCards && !guns.empty()) { choices.push_back(guns.back()); guns.pop_back(); }
		while (choices.size() < 3 && !other.empty()) { choices.push_back(other.back()); other.pop_back(); }
		while (choices.size() < 3 && !guns.empty()) { choices.push_back(guns.back()); guns.pop_back(); }
		shuffleList(choices);
		choice = choices.size() / 2;
		choiceTicks = 0;
		setPage(LEVELUP);
	}
	bool onlyRifle()
	{
		for (int g = SPREAD; g < GUN_COUNT; g++)
			if (loadout.has(g)) return false;
		return true;
	}
	static void shuffleList(vector<int> &v)
	{
		for (int i = v.size() - 1; i > 0; i--) swap(v[i], v[rand() % (i + 1)]);
	}
	void moveChoice(int by)
	{
		choice = max(0, min((int)choices.size() - 1, choice + by));
	}
	// Ignored for a moment, so a button mashed in battle doesn't pick for you.
	bool canChoose() { return choiceTicks >= 30; }
	void takeChoice()
	{
		if (page != LEVELUP || !canChoose()) return;
		int u = choices.at(choice);
		switch (u)
		{
		case MORE_DAMAGE: ++loadout.damage; break;
		case MORE_RATE: ++loadout.rate; break;
		case MORE_MINES: ++loadout.mines; ++minesLeft; break;
		case MORE_SPEED: ++loadout.speed; Ship.setSpeedScale(loadout.speedScale()); break;
		case FIX_SHIP:
		{
			float healed = min(10.0f, 20 - Ship.getHealth());
			Ship.setHealth(Ship.getHealth() + healed);
			Ship.setHitSum(max(0.0f, Ship.getHitSum() - healed));
			break;
		}
		case FIX_EARTH: EarthHealth = min(100, EarthHealth + 25); break;
		default:
			++loadout.guns[u - GET_SPREAD + SPREAD]; // a new gun, or the same one better
		}
		setPage(GAMEPLAY);
	}

	const Loadout &getLoadout() { return loadout; }
	int getKills() { return kills; }
	int getLevel() { return level; }
	float getLevelProgress() { return min(1.0f, killsThisLevel / (float)killsForLevel(level)); }
	int getMinesLeft() { return minesLeft; }
	const vector<Mine> &getMines() { return mines; }
	const vector<Blast> &getBlasts() { return blasts; }
	const vector<int> &getChoices() { return choices; }
	int getChoice() { return choice; }
	float getChoiceFade() { return min(1.0f, choiceTicks / 30.0f); }
	const string &getMessage() { return message; }
	int getMessageTicks() { return messageTicks; }

	void setPage(int p)
	{
		this->page = p;
	}
	//void loadLoadMenu()
	//{
	//}
	//void loadOptionsMenu()
	//{
	//}
	//void MenuOption()
	//{
	//}
	void addAsteroid()
	{
		MA.releaseAstroid();

	}
	void addBullet()
	{
		Ship.addBullet();

	}
	vector<Button> &getButtons()
	{
		return Buttons;
	}
	ManagerAsteroid &getAsteroidManager()
	{
		return MA;
	}
	Grid &getGrid()
	{
		return grid;
	}
	SpaceShip &getShip()
	{
	
		return Ship;
	}

};

#endif
