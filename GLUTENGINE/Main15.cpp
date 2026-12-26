#include "cGameManager.h"
#include "cGrid.h"
#include "cMesh.h"
#include "cShader.h"
#include "cTexture.h"
#include "SpaceShip.h"
#include "cVaccum.h"
#include "cDFSMissile.h"
#include "AStarMissile.h"
#include "cBullet.h"
#include "BASICSHADER.h"
#include "cManagerAsteroid.h"
#include"cObjectLoader.h"

#include <FG/glut.h>



#include "stb_image.h"
#include "cModel.h"
#include "cPixelFont.h"


int WIDTH = 1280;
int HEIGHT = 768;
enum Pages
{
	PAGE_MAIN_MENU,
	PAGE_GAME_RENDER,
	PAGE_OPTION_MENU,
	PAGE_LOAD_MENU,
	PAGE_INGAME_MENU,
	PAGE_CONTROLLS_MENU,
	PAGE_GAME_OVER = 7,
	PAGE_LEVEL_UP = 8
};

int page = PAGE_MAIN_MENU;

//GLOABAL VERABLES
float angle = 0.0f;
float deltaMove = 0.0f;
float HorizontalMove = 0.0f;
float VerticalMove = 0.0f;

float HMove = 0.0f;
float VMove = 0.0f;
float rot = 0;
GameManager GM;


////////////////////////////////////////////////
Model3D HM3("./res/meshes/HM3.obj");
Model3D Rock("./res/meshes/Asteroid001.obj");
Shader Shade;
Mesh Ship;
Texture2D Skin;
Texture2D BackGroundSkin;

//Texture2D ShipSkin("./res/textures/HM3_03.bmp");
Transform Trans;
Camera camera;
///////////////////////////////////////
string TITLE;

// Pictures, in the order main() loads them.
enum Pictures { HANGAR_PIC, SPACE_PIC, ROCK_PIC, COCKPIT_PIC, DEAD_EARTH_PIC, SHIP_PIC };


void update();
void drawAxis();
void drawAll();

void drawZline();
void drawYline();
void drawXline();
void drawBorders();

void initRendering();
void renderScene(void);
void DrawVerticalLine();
void drawGrid02(Grid &grid);
void changeSize(int w, int h);
void DrawRightBVerticleborder();
void drawGrid(Grid &grid);
void drawShip(Grid &grid, SpaceShip &Ship);



///////////////////////////////////////////////////////////////////////
void drawModelAsteroids(Texture2D & T2D, int i, ManagerAsteroid &MA);

void pressKey(int key, int xx, int yy);
void releaseKey(int key, int x, int y);
void drawAllBullets(SpaceShip &Ship);
void keyboardKeyUp(unsigned char key, int x, int y);

void drawParticles();
void drawNextAsteroid(ManagerAsteroid &MA);
void drawMines();
void drawLaser();
void drawRunInfo();
void drawLevelUp();
void drawMenuScreen(const string &title, float r, float g, float b, float dim);
void drawControls();
void drawRunSummary();
void beginEffects();
void endEffects();
void drawGlow(float x, float y, float radius, float r, float g, float b, float edge);
void processNormalKeys(unsigned char key, int xx, int yy);
void drawTile(float x, float y, float z, float h, float w, float r, float g, float b);
void mouseButton(int btn, int state, int x, int y);

void drawShipMenu(Texture2D & T2D, Model3D &mod);
//void drawShipMenu(Texture2D & T2D);
void processRot();


// Flat pictures (menus, labels, background) are never lit.
void drawTexturedPlane(float x, float y, float z, Texture2D & T2D, int texture, float scale, float w, float h)
{
	glEnable(GL_TEXTURE_2D);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
	T2D.Bind(texture);

	glColor3f(0.863f, 0.863f, 0.863f); // same grey as the buttons
	glBegin(GL_QUADS);
	glTexCoord2f(0, 0);    glVertex3f(x, y + h, z);
	glTexCoord2f(1, 0);    glVertex3f(x + w, y + h, z);
	glTexCoord2f(1, 1);    glVertex3f(x + w, y, z);
	glTexCoord2f(0, 1);    glVertex3f(x, y, z);
	glEnd();

	glDisable(GL_TEXTURE_2D);
}


// Only 3D models are lit. MODULATE multiplies the texture by the light;
// DECAL would paint over it.
void beginLitModels(Texture2D &skin, int texture)
{
	glEnable(GL_LIGHTING);
	glEnable(GL_CULL_FACE);
	glEnable(GL_TEXTURE_2D);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	skin.Bind(texture);
	glColor3f(1, 1, 1);
}
void endLitModels()
{
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_CULL_FACE);
	glDisable(GL_LIGHTING);
}

void DrawMesh(Model3D &mod, Texture2D &skin, int b, float scale, float posX, float posY, float posZ, float rotX, float roty)
{
	beginLitModels(skin, b);
	glPushMatrix();
	glTranslatef(posX, posY, posZ);
	glRotatef(-rotX, 1, 0.0, 0.0f);
	glRotatef(roty, 0.0, 1, 0.0f);
	glScalef(scale, scale, scale);
	mod.DrawMesh();
	glPopMatrix();
	endLitModels();
}
#ifdef HM3_GAMEPAD
void updateGamepad(); // gamepad.cpp
#endif

// Every gun has its own button, but only one fires at a time: the one pressed
// last. That gun shoots at once, then keeps shooting while its button is down.
// Only a press made during play counts, so choosing a menu item never fires.
// Source 0 is keyboard and mouse, 1 is the controller.
bool gunHeld[2][GUN_COUNT];
int newestGun = -1, tappedGun = -1, fireWait = 0;
int firingGun = -1; // for the weapon panel
void holdGun(int source, int gun, bool down)
{
	static bool wasDown[2][GUN_COUNT];
	bool press = down && !wasDown[source][gun];
	wasDown[source][gun] = down;
	if (!down) gunHeld[source][gun] = false;
	if (!press || GM.getPage() != PAGE_GAME_RENDER || !GM.canFire(gun)) return;
	gunHeld[source][gun] = true;
	newestGun = tappedGun = gun;
}
void fireHeldGuns()
{
	if (GM.getPage() == PAGE_LEVEL_UP)
		return; // keep firing after the choice if the button never came up
	if (GM.getPage() != PAGE_GAME_RENDER)
	{
		for (int g = 0; g < GUN_COUNT; g++) gunHeld[0][g] = gunHeld[1][g] = false;
		newestGun = tappedGun = firingGun = -1;
		fireWait = 0;
		GM.setLaser(false);
		return;
	}
	if (fireWait > 0) --fireWait;
	if (newestGun < 0 || !(gunHeld[0][newestGun] || gunHeld[1][newestGun]))
	{
		newestGun = -1;
		for (int g = 0; g < GUN_COUNT; g++)
			if (gunHeld[0][g] || gunHeld[1][g]) newestGun = g;
	}
	// A quick tap still shoots, even if the button is already up again.
	int gun = tappedGun >= 0 ? tappedGun : newestGun;
	firingGun = gun;
	GM.setLaser(gun == LASER && fireWait == 0);
	if (gun < 0 || fireWait > 0) return;
	tappedGun = -1;
	if (gun == LASER) return;
	GM.fireGun(gun);
	fireWait = GM.getFireDelay(gun);
}

// Movement happens once per drawn frame, so draw at a steady 60 or so a second.
void tick(int)
{
#ifdef HM3_GAMEPAD
	updateGamepad();
#endif
	fireHeldGuns();
	glutTimerFunc(16, tick, 0);
	glutPostRedisplay();
}

// Fit the game's 1280x768 picture inside whatever size the window really is.
int windowW = WIDTH, windowH = HEIGHT;
void setupLighting();
void setGameViewport()
{
	int w = windowW, h = windowW * HEIGHT / WIDTH;
	if (h > windowH) { h = windowH; w = windowH * WIDTH / HEIGHT; }
	glViewport((windowW - w) / 2, (windowH - h) / 2, w, h);
}

int main(int argc, char **argv)
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);
	glutInitWindowPosition(500, 50);
	glutInitWindowSize(WIDTH, HEIGHT);
	glutCreateWindow("GAME");
	glewInit();
	initRendering();





	// Same order as the Pictures list above.
	Skin.InitText02("./res/textures/Bay.png");
	Skin.InitText02("./res/textures/BG.jpg");
	Skin.InitText02("./res/textures/AsteroidText.jpg");
	Skin.InitText02("./res/textures/InShip.png");
	Skin.InitText02("./res/textures/DeadEarth.jpg");
	//SHIP: the logo on a solid white hull, so light can shade all of it
	Skin.InitText02("./res/textures/SkysharkAqua.png", true);

	//modelA.initModel("./res/meshes/HM3.obj");

	GM.setBodies(Rock.GetCorners(), HM3.GetCorners());

	// register callbacks
	glutDisplayFunc(renderScene);
	glutReshapeFunc(changeSize);
	glutTimerFunc(16, tick, 0);
	glutMouseFunc(mouseButton);
	glutIgnoreKeyRepeat(1);

	glutSpecialFunc(pressKey);
	glutSpecialUpFunc(releaseKey);

	glutKeyboardFunc(processNormalKeys);
	glutKeyboardUpFunc(keyboardKeyUp);
	// enter GLUT event processing cycle
	glutMainLoop();

	return 1;

}
/////////////////////////////////////////////////////////////FUNCTION DEFINITIONS///////////////////////////////////////////////////////
void renderScene(void) {

	update();


	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	

	setGameViewport();
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glTranslatef(0, 0, -30);

	switch (GM.getPage())
	{
	case PAGE_MAIN_MENU:
		glTranslatef(-50, -30, -50);
		drawTexturedPlane(-10, -8, -6, Skin, HANGAR_PIC, .5, 120, 105);
		drawShipMenu(Skin, HM3);
		drawMenuScreen("SKYSHARK", 0.3f, 0.9f, 1, 0);
		break;

	case PAGE_LEVEL_UP: // the frozen battle, with the cards on top
	case PAGE_GAME_RENDER:
		glTranslatef(-GM.getShip().getPosX(), -GM.getShip().getPosY() - 30, -65);
		drawAll();
		drawBorders();
		drawRunInfo();
		if (GM.getPage() == PAGE_LEVEL_UP)
			drawLevelUp();
		break;

	case PAGE_OPTION_MENU:
		GM.setPage(1);
		break;

	case PAGE_INGAME_MENU:
		glTranslatef(-50, -30, -50);
		drawTexturedPlane(-10, -10, -4, Skin, COCKPIT_PIC, .5, 120, 100);
		drawMenuScreen("PAUSED", 1, 0.9f, 0.3f, 0.45f);
		break;

	case PAGE_CONTROLLS_MENU:
		glTranslatef(-50, -30, -50);
		drawTexturedPlane(-10, -10, -4, Skin, COCKPIT_PIC, .5, 120, 100);
		drawMenuScreen("CONTROLS", 1, 0.9f, 0.3f, 0.7f);
		drawControls();
		break;

	case PAGE_GAME_OVER:
		glTranslatef(-50, -30, -50);
		drawTexturedPlane(-10, -4, -4, Skin, DEAD_EARTH_PIC, .5, 120, 67.5f);
		drawMenuScreen("GAME OVER", 1, 0.35f, 0.3f, 0);
		drawRunSummary();
		break;
	}

	glutSwapBuffers();
}


void drawShipMenu(Texture2D & T2D, Model3D &mod)
{
	DrawMesh(mod, T2D, SHIP_PIC, 7.0, 50, 25, 10, 0, rot);
}
void drawPlayer()
{
	glm::mat4 turn(GM.getShipTurn());
	beginLitModels(Skin, SHIP_PIC);
	glPushMatrix();
	glTranslatef(GM.getShip().getPosX(), GM.getShip().getPosY(), GM.getShip().getPosZ());
	glMultMatrixf(&turn[0][0]);
	glScalef(SHIP_SCALE, SHIP_SCALE, SHIP_SCALE);
	HM3.DrawMesh();
	glPopMatrix();
	endLitModels();
}
void drawAll()
{

	// The background follows the ship at half speed, so it always fills the
	// screen however wide the field gets, and looks far away.
	float drift = (GM.getShip().getPosX() - START_WIDTH / 2) * 0.5f;
	drawTexturedPlane(-70 + drift, -40, -3, Skin, SPACE_PIC, .5, 200, 150);

	drawPlayer();
	drawNextAsteroid(GM.getAsteroidManager());
	drawMines();
	drawModelAsteroids(Skin, 0, GM.getAsteroidManager());



	//DrawRightBVerticleborder();
	//DrawVerticalLine();
	drawLaser();
	drawAllBullets(GM.getShip());
	drawParticles();

	//drawModel(Skin, modelA, 1, GM.getShip());
	//drawShipLite(Skin, GM.getShip());
	drawAxis();



}
void drawModelAsteroids(Texture2D & T2D, int i, ManagerAsteroid &MA)
{
	beginLitModels(T2D, ROCK_PIC);
	for (int i = 0; i < MA.getClusterSize(); i++)
	{
		// Bright red just after a hit, then a red tint while it's damaged.
		// ADD puts the red on top of the dark texture; MODULATE would dim it.
		Asteroid &rock = MA.GetAsteroid(i);
		// Comets glow orange, and splitters and their shards glow green.
		bool green = rock.getKind() == SPLITTER || rock.getKind() == SHARD;
		bool glows = green || rock.getKind() == COMET;
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, rock.isFlashing() || glows ? GL_ADD : GL_MODULATE);
		if (rock.isFlashing()) glColor3f(1.0f, 0.0f, 0.0f);
		else if (green) rock.isDamaged() ? glColor3f(0.45f, 0.3f, 0.0f) : glColor3f(0.0f, 0.42f, 0.12f);
		else if (glows) glColor3f(0.75f, 0.32f, 0.0f);
		else if (rock.isDamaged()) glColor3f(1.0f, 0.45f, 0.4f);
		else glColor3f(1, 1, 1);

		glPushMatrix();
		glTranslatef(MA.getAsteroidPosX(i), MA.getAsteroidPosY(i), MA.getAsteroidPosZ(i));
		float size = ROCK_SCALE * rock.getSize();
		glScalef(size, size, size);
		glRotatef(rot, 0.0, 1.0, 1.0f);
		Rock.DrawMesh();
		glPopMatrix();
	}
	endLitModels();
}
void processRot()
{
	rot += .3;

	if (rot > 360)
		rot = 0;
}
// One sun, up and to the left, a little toward the viewer. The last 0 in its
// position makes it a direction, so every rock is lit from the same side.
// Call while the view is still untouched, so the sun stays put on screen.
void setupLighting()
{
	GLfloat ambient[] = { 0.25f, 0.25f, 0.25f, 1.0f };
	GLfloat sunColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	GLfloat sunDirection[] = { -0.6f, 0.8f, 0.7f, 0.0f };
	glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, sunColor);
	glLightfv(GL_LIGHT0, GL_POSITION, sunDirection);
	glEnable(GL_LIGHT0);
	glEnable(GL_COLOR_MATERIAL);
	glEnable(GL_NORMALIZE);
}
void processNormalKeys(unsigned char key, int xx, int yy)
{
	switch (GM.getPage())
	{
	case PAGE_MAIN_MENU:
	{
		
		switch (key)
		{
		case 27:
		{
			exit(0);
			break;
		}
		case 32: // SPACEBAR
		{
			GM.Action(GM.getButtons().at(GM.getCurrentButton()).getAction());
			GM.setPage(GM.getButtons().at(GM.getCurrentButton()).getAction());
			break;

		}
		case 119://w
		{
			GM.HighlightUp(GM.getButtons());

			break;
		}
		case 115://s
		{
			GM.HighlightDown(GM.getButtons());
			break;
		}

		}
		break;
	}
	case PAGE_GAME_RENDER:
	{
		switch (key)
		{
		case 27:
		{
			GM.Action(4);
			GM.setPage(4);
			break;
		}
		case 32: // SPACEBAR
			GM.dropMine();
			break;
		case 'e': holdGun(0, SPREAD, true); break;
		case 'q': holdGun(0, HOMING, true); break;
		case 119://w
		{
			cout << "w";
			VerticalMove = (1.0f); break;
		}
		case 97://a
		{
			cout << "a";
			HorizontalMove = (-1.0f); break;
		}
		case 115://s
		{
			VerticalMove = (-1.0f); break;
		}
		case 100://d
		{
			HorizontalMove = (1.0f); break;
		}
		}
		break;
	}
	case PAGE_LEVEL_UP:
	{
		switch (key)
		{
		case 32: GM.takeChoice(); break; // SPACEBAR
		case 'a': case 'w': GM.moveChoice(-1); break;
		case 'd': case 's': GM.moveChoice(1); break;
		}
		break;
	}
	case PAGE_INGAME_MENU:
	{
		switch (key)
		{
		case 32: // SPACEBAR
		{			
			GM.setPage(GM.getButtons().at(GM.getCurrentButton()).getAction());
			GM.Action(GM.getButtons().at(GM.getCurrentButton()).getAction());
			break;
		}
		case 119://w
		{
			GM.HighlightUp(GM.getButtons());
			break;
		}

		case 115://s
		{
			GM.HighlightDown(GM.getButtons());
			break;
		}

		}
		break;

	}
	case PAGE_CONTROLLS_MENU:
		switch (key)
		{
		case 32: // SPACEBAR
		{
			GM.setPage(GM.getButtons().at(GM.getCurrentButton()).getAction());
			GM.Action(GM.getButtons().at(GM.getCurrentButton()).getAction());
			break;
		}
		case 119://w
		{
			GM.HighlightUp(GM.getButtons());
			break;
		}

		case 115://s
		{
			GM.HighlightDown(GM.getButtons());
			break;
		}

		}
		break;
	case PAGE_GAME_OVER:
		switch (key)
		{
		case 32: // SPACEBAR
		{
			GM.setPage(GM.getButtons().at(GM.getCurrentButton()).getAction());
			GM.Action(GM.getButtons().at(GM.getCurrentButton()).getAction());
			break;
		}
		case 119://w
		{
			GM.HighlightUp(GM.getButtons());
			break;
		}

		case 115://s
		{
			GM.HighlightDown(GM.getButtons());
			break;
		}

		}
		break;
	}
}
void pressKey(int key, int xx, int yy) {

	switch (key) {
	case GLUT_KEY_LEFT: HMove = (-0.05f); break;
	case GLUT_KEY_RIGHT: HMove = (0.05f);  break;
	case GLUT_KEY_UP: VMove = (0.05f); break;
	case GLUT_KEY_DOWN: VMove = (-0.05f); break;
	}
}
void releaseKey(int key, int x, int y) {



	switch (key) {
	case GLUT_KEY_LEFT:
	case GLUT_KEY_RIGHT:HMove = 0;
		cout << "\nX:" << GM.getShip().getPosX() << endl; ; break;



	case GLUT_KEY_UP:
	case GLUT_KEY_DOWN: VMove = 0;
		cout << "\nY:" << GM.getShip().getPosY() << endl; ; break;
	}
}
void keyboardKeyUp(unsigned char key, int x, int y)
{
	// On every page: a key let go in a menu must still stop the ship.
	switch (key)
	{
	case 'w':
	case 's': VerticalMove = 0; break;
	case 'a':
	case 'd': HorizontalMove = 0; break;
	case 'e': holdGun(0, SPREAD, false); break;
	case 'q': holdGun(0, HOMING, false); break;
	}
}
void changeSize(int w, int h) {

	windowW = w;
	windowH = h;

	//if (h == 0)
	//	h = 1;

	float ratio = WIDTH * 1.0 / HEIGHT;

	//// Use the Projection Matrix
	glMatrixMode(GL_PROJECTION);

	//// Reset Matrix
	glLoadIdentity();

	//// Set the viewport to be the entire window
	setGameViewport();

	//// Set the correct perspective.
	gluPerspective(45.0f, ratio, 0.1f, 100.0f);

	//// Get Back to the Modelview
	glMatrixMode(GL_MODELVIEW);


}

void drawGrid(Grid &grid)
{
	int startTile = 0;

	float x = grid.getTilePosX(startTile);
	float y = grid.getTilePosY(startTile);
	float z = 0.0f;
	float w = grid.getTileWidth(startTile);
	float h = grid.getTileHeight(startTile);

	float gapR = grid.getTileGap();
	float gapB = grid.getTileGap();

	float red = 1.0;
	float green = 1.0;
	float blue = 1.0;

	for (int r = 0; r < grid.getRow(); r++)
	{
		//x = 0;
		//y += gapB;
		for (int c = 0; c < grid.getCol(); c++)
		{
			/*if ((c * r) % 2 == 0)
			{
			red = 0.0f;
			}*/
			drawTile(x, y, z, w, h, red, green, blue);
			//x += gapR;
		}
	}
}
void drawGrid02(Grid &grid)
{
	for (int i = 0; i < (grid.getRow() * grid.getCol()); i++)
	{
		int red = 0, green = 0, blue = 0;
		char val = grid.getTileValue(i);
		switch (val)
		{
		case 'x'://UNOWN
		{
			red = 1.0f;
			green = 1.0f;
			blue = 1.0f;
			break;
		}
		case '|': //OBSTICLE
		{
			red = 0.0f;
			green = 0.0f;
			blue = 0.0f;
			break;
		}
		case 'o'://SEEN
		{
			red = 1.0f;
			green = 1.0f;
			blue = 0.0f;
			break;
		}
		case '-'://visited
		{
			red = 0.0f;
			green = 1.0f;
			blue = 1.0f;
			break;
		}
		case '#': //GOAL
		{
			red = 1.0f;
			green = 0.0f;
			blue = 0.0f;

			break;
		}
		case '~'://START
		{
			red = 0.0f;
			green = 1.0f;
			blue = 0.0f;
			break;
		}


		}
		drawTile
		(
			grid.getTilePosX(i),
			grid.getTilePosY(i),
			0.0f,
			grid.getTileW(),
			grid.getTileH(),
			red, green, blue
		);
	}
}


void drawTile(float x, float y, float z, float h, float w, float r, float g, float b)

{
	glPushMatrix();
	glBegin(GL_POLYGON);
	glColor3f(r, g, b);

	glVertex3f(x, y, z);
	glVertex3f(x + w, y, z);
	glVertex3f(x + w, y + h, z);
	glVertex3f(x, y + h, z);
	glEnd();
	glPopMatrix();
}
void drawAllBullets(SpaceShip &ship)
{
	beginEffects();
	for (int i = 0; i < ship.getClipSize(); i++)
	{
		float x = ship.getBulletPosX(i), y = ship.getBulletPosY(i);
		const Bullet &b = ship.GetBullet(i);
		if (b.homing) // a green missile with a fading tail
		{
			glm::vec2 d = glm::normalize(glm::vec2(b.vx, b.vy)), side(-d.y, d.x);
			for (int k = 5; k > 0; k--)
				drawGlow(x - d.x * k * 0.7f, y - d.y * k * 0.7f, 0.9f - 0.1f * k, 0.15f, 0.7f - 0.08f * k, 0.2f, 0);
			drawGlow(x, y, 1.6f, 0.2f, 1.0f, 0.3f, 0);
			glColor4f(0.6f, 1, 0.6f, 1);
			glBegin(GL_TRIANGLES);
			glVertex3f(x + d.x * 1.3f, y + d.y * 1.3f, 0);
			glVertex3f(x - d.x * 0.9f + side.x * 0.65f, y - d.y * 0.9f + side.y * 0.65f, 0);
			glVertex3f(x - d.x * 0.9f - side.x * 0.65f, y - d.y * 0.9f - side.y * 0.65f, 0);
			glEnd();
			continue;
		}
		drawGlow(x, y, BULLET_RADIUS * 2, 1.0f, 0.6f, 0.0f, 0);  // soft glow
		drawGlow(x, y, BULLET_RADIUS, 1.0f, 1.0f, 0.3f, 1);      // the bullet itself
	}
	endEffects();
}



// A filled circle that fades from its middle color to nothing at the edge.
void drawGlow(float x, float y, float radius, float r, float g, float b, float edge)
{
	glBegin(GL_TRIANGLE_FAN);
	glColor4f(r, g, b, 1);
	glVertex3f(x, y, 0);
	glColor4f(r, g, b, edge);
	for (int i = 0; i <= 16; i++)
		glVertex3f(x + cos(i * 0.3926991f) * radius, y + sin(i * 0.3926991f) * radius, 0);
	glEnd();
}
// Bullets and particles are see-through and go on top of everything else.
void beginEffects()
{
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST);
}
void endEffects()
{
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
}
// Shows where the next rock will appear and how big it is: a ring its size, an
// arrow, and a faint lane below. It goes from yellow to red as the time nears.
void drawNextAsteroid(ManagerAsteroid &MA)
{
	if (!MA.hasNext()) return;
	float y = MA.getNextY(), near = MA.getNextNearness();
	float alpha = 0.35f + 0.65f * near;

	beginEffects();
	for (int n = 0; n < MA.getNextCount(); n++)
	{
	AsteroidKind kind = MA.getNextKind(n);
	float x = MA.getNextX(n), r = ROCK_SCALE * rockStats(kind).size;
	// Yellow to red, but blue for comets and green for splitters.
	float red = kind == COMET ? 0.2f : kind == SPLITTER ? 0.25f : 1.0f;
	float green = kind == COMET ? 0.75f : kind == SPLITTER ? 1.0f : 0.85f - 0.7f * near;
	float blue = kind == COMET ? 1.0f : kind == SPLITTER ? 0.35f : 0.1f;
	glBegin(GL_QUADS); // lane
	glColor4f(red, green, blue, 0.25f * alpha);
	glVertex3f(x - r, y, 0);
	glVertex3f(x + r, y, 0);
	glColor4f(red, green, blue, 0);
	glVertex3f(x + r, y - 28, 0);
	glVertex3f(x - r, y - 28, 0);
	glEnd();

	glColor4f(red, green, blue, alpha);
	glLineWidth(3);
	glBegin(GL_LINE_LOOP); // ring
	for (int i = 0; i < 32; i++)
		glVertex3f(x + cos(i * 0.19634954f) * r, y + sin(i * 0.19634954f) * r, 0);
	glEnd();

	float tip = y - r - 3.2f + 0.5f * sin(near * 25); // arrow, bobbing
	glBegin(GL_TRIANGLES);
	glVertex3f(x, tip, 0);
	glVertex3f(x + 1.5f, tip + 2.2f, 0);
	glVertex3f(x - 1.5f, tip + 2.2f, 0);
	if (kind == COMET) // a second arrow means fast
	{
		glVertex3f(x, tip - 2.4f, 0);
		glVertex3f(x + 1.5f, tip - 0.2f, 0);
		glVertex3f(x - 1.5f, tip - 0.2f, 0);
	}
	glEnd();
	}
	endEffects();
}
// One solid blue line: a soft edge, a bright band, and a white-hot middle.
void drawLaser()
{
	if (!GM.isLaserOn()) return;
	static int age = 0;
	float x = GM.getShip().getPosX(), bottom = GM.getLaserBottom(), top = GM.getLaserTop() + 25;
	float reach = GM.getLoadout().laserReach() * (1 + 0.06f * sin(++age * 0.9f));
	beginEffects();
	glBegin(GL_QUADS);
	for (int side = -1; side <= 1; side += 2) // fades out past the edge that hurts
	{
		glColor4f(0.1f, 0.4f, 1, 0.55f);
		glVertex3f(x + side * reach, bottom, 0);
		glVertex3f(x + side * reach, top, 0);
		glColor4f(0.1f, 0.4f, 1, 0);
		glVertex3f(x + side * (reach + 0.8f), top, 0);
		glVertex3f(x + side * (reach + 0.8f), bottom, 0);
	}
	const float widths[] = { 1, 0.65f, 0.25f };
	const float colors[][3] = { { 0.1f, 0.4f, 1 }, { 0.3f, 0.65f, 1 }, { 0.9f, 0.97f, 1 } };
	for (int i = 0; i < 3; i++)
	{
		float w = reach * widths[i];
		glColor4f(colors[i][0], colors[i][1], colors[i][2], 0.9f);
		glVertex3f(x - w, bottom, 0);
		glVertex3f(x + w, bottom, 0);
		glVertex3f(x + w, top, 0);
		glVertex3f(x - w, top, 0);
	}
	glEnd();
	drawGlow(x, bottom, reach + 0.9f, 0.6f, 0.85f, 1, 0);
	endEffects();
}
void drawMines()
{
	beginEffects();
	const vector<Mine> &mines = GM.getMines();
	for (size_t i = 0; i < mines.size(); i++)
	{
		float blink = mines[i].age % 40 < 20 ? 1.0f : 0.35f;
		drawGlow(mines[i].x, mines[i].y, 2.6f, blink, 0.15f * blink, 0.1f * blink, 0);
		drawGlow(mines[i].x, mines[i].y, 1.2f, 0.4f, 0.08f, 0.08f, 1);
		drawGlow(mines[i].x, mines[i].y, 0.5f, blink, 0.45f * blink, 0.35f * blink, 1);
	}
	const vector<Blast> &blasts = GM.getBlasts();
	for (size_t i = 0; i < blasts.size(); i++)
	{
		const Blast &b = blasts[i];
		float t = b.age / (float)BLAST_TICKS, r = b.radius * min(1.0f, 0.4f + t * 2);
		glColor4f(1, 0.7f - 0.5f * t, 0.15f, 0.55f * (1 - t));
		glBegin(GL_TRIANGLE_FAN);
		for (int k = 0; k < 32; k++)
			glVertex3f(b.x + cos(k * 0.19634954f) * r, b.y + sin(k * 0.19634954f) * r, 0);
		glEnd();
		glColor4f(1, 0.95f, 0.6f, 1 - t);
		glLineWidth(4);
		glBegin(GL_LINE_LOOP);
		for (int k = 0; k < 32; k++)
			glVertex3f(b.x + cos(k * 0.19634954f) * r, b.y + sin(k * 0.19634954f) * r, 0);
		glEnd();
	}
	endEffects();
}
void box(float x, float y, float w, float h)
{
	glBegin(GL_QUADS);
	glVertex3f(x, y, 0);
	glVertex3f(x + w, y, 0);
	glVertex3f(x + w, y + h, 0);
	glVertex3f(x, y + h, 0);
	glEnd();
}
// Screen space for menus and meters: x runs from -12 to 112, y from -7 to 67.
void beginScreen()
{
	glPushMatrix();
	glLoadIdentity();
	glTranslatef(-50, -30, -90);
	beginEffects();
}
void endScreen()
{
	endEffects();
	glPopMatrix();
}
// The look every menu, meter and upgrade card shares: a dark panel with a thin
// edge, bright when chosen.
void drawCard(float x, float y, float w, float h, bool on, float alpha, float edge = 0.7f, float fill = 1)
{
	glColor4f(0.08f, 0.1f, 0.15f, alpha * fill);
	box(x, y, w, h);
	on ? glColor4f(0, 1, 1, alpha) : glColor4f(0.35f, 0.4f, 0.45f, alpha);
	box(x - edge, y - edge, w + 2 * edge, edge);
	box(x - edge, y + h, w + 2 * edge, edge);
	box(x - edge, y, edge, h);
	box(x + w, y, edge, h);
}
void drawMeterBar(float x, float y, float w, float h, float full, float r, float g, float b)
{
	full = max(0.0f, min(1.0f, full));
	glColor4f(0.2f, 0.23f, 0.28f, 1);
	box(x, y, w, h);
	glColor4f(r, g, b, 1);
	box(x, y, w * full, h);
}
// Health: the bar turns red and blinks when there isn't much left.
void drawHealth(const string &name, float y, float full, float r, float g, float b)
{
	static int blink = 0;
	++blink;
	glColor4f(r, g, b, 1);
	drawText(name, -8.5f, y, 2);
	if (full <= 0.3f)
	{
		r = blink % 60 < 30 ? 1.0f : 0.6f;
		g = b = 0.15f;
	}
	drawMeterBar(1.5f, y, 21, 2, full, r, g, b);
}
// A title at the top and the page's buttons at the lower right, over a picture
// dimmed by "dim".
void drawMenuScreen(const string &title, float r, float g, float b, float dim)
{
	beginScreen();
	glColor4f(0, 0, 0.05f, dim);
	box(-60, -40, 220, 140);

	const float size = 6, half = textWidth(title, size) / 2;
	drawCard(50 - half - 4, 52, 2 * half + 8, size + 5, false, 1, 0.7f, 0.85f);
	glColor4f(r, g, b, 1);
	drawTextCentered(title, 50, 54.5f, size);

	vector<Button> &buttons = GM.getButtons();
	for (int i = 0; i < (int)buttons.size(); i++)
	{
		bool on = i == GM.getCurrentButton();
		float left = on ? 76 : 78, bottom = ((int)buttons.size() - 1 - i) * 9.5f - 3;
		drawCard(left, bottom, 30, 7, on, 1);
		on ? glColor4f(1, 1, 1, 1) : glColor4f(0.6f, 0.65f, 0.7f, 1);
		drawTextCentered(buttons[i].getName(), left + 15, bottom + 2.1f, 2.8f);
	}
	endScreen();
}
void drawControls()
{
	static const char *rows[][3] = {
		{ "", "KEYBOARD", "CONTROLLER" },
		{ "MOVE", "W A S D", "LEFT STICK" },
		{ "MACHINE", "LEFT MOUSE", "A" },
		{ "LASER", "RIGHT MOUSE", "X" },
		{ "SPREAD", "E", "Y" },
		{ "HOMING", "Q", "RT" },
		{ "MINE", "SPACE", "B" },
		{ "PAUSE", "ESC", "START" },
		{ "PICK", "SPACE", "A" },
	};
	beginScreen();
	drawCard(-4, 3, 74, 41, false, 1, 0.7f, 0.9f);
	for (int i = 0; i < 9; i++)
	{
		float y = 39.5f - i * 4.25f;
		glColor4f(1, 0.9f, 0.3f, 1);
		drawText(rows[i][0], 0, y, 2.4f);
		i ? glColor4f(0.9f, 0.9f, 0.9f, 1) : glColor4f(0.3f, 0.9f, 1, 1);
		drawText(rows[i][1], 23, y, 2.4f);
		drawText(rows[i][2], 47, y, 2.4f);
	}
	endScreen();
}
void drawRunSummary()
{
	string text = "LEVEL " + to_string(GM.getLevel()) + " - " + to_string(GM.getKills()) + (GM.getKills() == 1 ? " KILL" : " KILLS");
	float half = textWidth(text, 2.4f) / 2;
	beginScreen();
	drawCard(50 - half - 3, 44, 2 * half + 6, 5.4f, false, 1, 0.7f, 0.85f);
	glColor4f(1, 1, 1, 1);
	drawTextCentered(text, 50, 45.5f, 2.4f);
	endScreen();
}
// One tile per button: which weapon it fires, and its level or the mines left.
void drawWeaponTile(int place, const string &button, const string &name, Tint t, int full, int total, bool on)
{
	const float w = 9, x = 65 + place * w, mid = x + w / 2;
	bool have = full > 0;
	if (on)
	{
		glColor4f(t.r, t.g, t.b, 0.3f);
		box(x, -6, w, 8.5f);
	}
	have ? glColor4f(t.r, t.g, t.b, 1) : glColor4f(0.4f, 0.43f, 0.48f, 1);
	drawTextCentered(button, mid, -0.6f, 2.4f);
	drawTextCentered(name, mid, -2.9f, 1.4f);
	const float size = total > 5 ? 0.75f : 1.1f, step = size + 0.3f;
	for (int i = 0; i < total; i++)
	{
		i < full ? glColor4f(t.r, t.g, t.b, 1) : glColor4f(0.25f, 0.28f, 0.33f, 1);
		box(mid - (total * step - 0.3f) / 2 + i * step, -5, size, 1.1f);
	}
}
void drawWeapons()
{
	const Loadout &l = GM.getLoadout();
	drawCard(65, -6, 45, 8.5f, false, 1, 0.4f, 0.8f);
	const int order[] = { MACHINE, LASER, SPREAD, HOMING };
	for (int i = 0; i < 4; i++)
	{
		int gun = order[i] == MACHINE ? l.mainGun() : order[i];
		drawWeaponTile(i, gunButton(gun), gunName(gun), gunTint(gun), l.guns[gun], TOP_GUN_LEVEL, firingGun == order[i]);
	}
	drawWeaponTile(4, "B", "MINES", MINE_TINT, GM.getMinesLeft(), l.mineLimit(), false);
}
// Level, kills, health and weapons, drawn over the battle.
void drawRunInfo()
{
	beginScreen();
	drawCard(22, 60.4f, 56, 5.8f, false, 1, 0.4f, 0.8f);
	drawMeterBar(23.5f, 61.3f, 53, 1.3f, GM.getLevelProgress(), 0.3f, 0.9f, 1);
	glColor4f(1, 1, 1, 1);
	drawText("LEVEL " + to_string(GM.getLevel()), 23.5f, 63.5f, 2);
	string kills = to_string(GM.getKills()) + (GM.getKills() == 1 ? " KILL" : " KILLS");
	drawText(kills, 76.5f - textWidth(kills, 2), 63.5f, 2);

	drawCard(-10, -6, 34, 8.5f, false, 1, 0.4f, 0.8f);
	drawHealth("SHIP", -1, GM.getShip().getHealth() / 20, 0.4f, 1, 0.5f);
	drawHealth("EARTH", -4.6f, GM.getEarthHealth() / 100.0f, 0.4f, 0.7f, 1);

	drawWeapons();

	if (GM.getMessageTicks() > 0)
	{
		glColor4f(1, 0.85f, 0.2f, min(1.0f, GM.getMessageTicks() / 40.0f));
		drawTextCentered(GM.getMessage(), 50, 44, 3.2f);
	}
	endScreen();
}
void drawLevelUp()
{
	const vector<int> &choices = GM.getChoices();
	const Loadout &l = GM.getLoadout();
	float fade = GM.getChoiceFade();
	beginScreen();
	glColor4f(0, 0, 0.05f, 0.7f * fade);
	box(-60, -40, 220, 140);
	glColor4f(1, 0.9f, 0.3f, fade);
	drawTextCentered("LEVEL UP!", 50, 52, 6);
	glColor4f(1, 1, 1, fade);
	drawTextCentered("CHOOSE ONE", 50, 46.5f, 2.4f);

	for (int i = 0; i < (int)choices.size(); i++)
	{
		const UpgradeText &u = upgradeText(choices[i]);
		bool on = i == GM.getChoice();
		const float w = 28, h = 30;
		float left = 50 - w / 2 + (i - (choices.size() - 1) / 2.0f) * 32, bottom = on ? 13 : 11, mid = left + w / 2;
		drawCard(left, bottom, w, h, on, fade);

		glColor4f(u.r, u.g, u.b, fade);
		box(mid - 4.5f, bottom + 18.5f, 9, 9);
		glColor4f(0.08f, 0.1f, 0.15f, fade);
		bool wide = string(u.icon).size() > 1;
		drawTextCentered(u.icon, mid, bottom + (wide ? 21 : 20), wide ? 4 : 6);
		glColor4f(u.r, u.g, u.b, fade);
		drawTextCentered(u.name, mid, bottom + 13.5f, 2.6f);
		glColor4f(0.9f, 0.9f, 0.9f, fade);
		drawTextCentered(u.line1, mid, bottom + 9, 1.7f);
		drawTextCentered(u.line2, mid, bottom + 6.2f, 1.7f);
		if (choices[i] <= GET_HOMING)
		{
			int had = l.guns[choices[i] - GET_SPREAD + SPREAD];
			glColor4f(0.4f, 1, 0.5f, fade);
			drawTextCentered(had ? "LEVEL " + to_string(had + 1) : string("NEW GUN"), mid, bottom + 1.8f, 1.9f);
		}
	}
	endScreen();
}
void drawParticles()
{
	const vector<Particle> &all = GM.getParticles();
	if (all.empty()) return;
	beginEffects();
	glBegin(GL_QUADS);
	for (size_t i = 0; i < all.size(); i++)
	{
		const Particle &p = all[i];
		float left = p.life / (float)p.lifeAtStart, s = p.size * (0.4f + 0.6f * left) / 2;
		// Turned square, spinning as it flies.
		float a = p.life * 0.25f + i, dx = cos(a) * s, dy = sin(a) * s;
		glColor4f(p.r, p.g, p.b, left);
		glVertex3f(p.x + dx, p.y + dy, 0);
		glVertex3f(p.x - dy, p.y + dx, 0);
		glVertex3f(p.x - dx, p.y - dy, 0);
		glVertex3f(p.x + dy, p.y - dx, 0);
	}
	glEnd();
	endEffects();
}
void drawShip(Grid &grid, SpaceShip &Ship)
{
	if (Ship.isActive())
		drawTile
		(
			Ship.getPosX(),
			Ship.getPosY(),
			Ship.getPosZ(),
			grid.getTileH(),
			grid.getTileW(),
			1.0f, 0.1, 1.0
		);

}

void drawBorders()
{
	float left = GM.getShip().getLowestX() - 3, right = GM.getShip().getHighestX() + 3, top = GM.getShip().getHighestY();
	glLineWidth(5);
	glBegin(GL_LINES);
	glColor3f(1, 1, 1);//White
	glVertex3f(left, 0, 0);
	glVertex3f(left, top, 0);
	glVertex3f(right, top, 0);
	glVertex3f(right, 0, 0);
	glEnd();
}
void drawZline()
{
	glPushMatrix();
	glLineWidth(5);
	glBegin(GL_LINES);
	
	glColor3f(0, 1, 0);//green
	glVertex3f(0, 0, 0);
	glVertex3f(0, 0, 10);
	glEnd();
	glPopMatrix();
}
void drawXline()
{
	glPushMatrix();
	glBegin(GL_LINES);
	glColor3f(1, 0, 0);//red
	glVertex3f(0, 0, 0);
	glVertex3f(10, 0, 0);
	glEnd();
	glPopMatrix();
}
void update()
{

	switch (GM.getPage())
	{
	case PAGE_INGAME_MENU:
		break;
	case PAGE_OPTION_MENU:
		break;
	case PAGE_GAME_OVER:
		break;
	case PAGE_MAIN_MENU:
		processRot();
		break;
	case PAGE_LEVEL_UP:
		GM.Update();
		break;
	case PAGE_GAME_RENDER:
	{
		processRot();
		GM.setRockRotation(rot);
		if (VerticalMove)
		{
			GM.getShip().moveShipVertical(VerticalMove);

		}
		else
			if (HorizontalMove)
			{
				GM.getShip().moveShipHorizontal(HorizontalMove);

			}

		if (VMove)
		{
			HMove--;

		}
		if (HMove)
		{
			HMove++;

		}
		GM.Update();

		break;
	}
	}

}
void drawYline()
{
	glPushMatrix();
	glBegin(GL_LINES);
	glColor3f(0, 0, 1);//blue
	glVertex3f(0, 0, 0);
	glVertex3f(0, 10, 0);
	glEnd();
	glPopMatrix();
}
void DrawRightBVerticleborder()
{
	glPushMatrix();
	glBegin(GL_LINES);
	glColor3f(1, 1, 1);//blue
	glVertex3f(2, 0, 0);
	glVertex3f(2, 1.5, 0);
	glEnd();
	glPopMatrix();

}
void DrawVerticalLine()
{
	glPushMatrix();
	glBegin(GL_LINES);
	glColor3f(1, 1, 1);
	glVertex3f(1, 0, 0);
	glVertex3f(1, 1.5, 0);
	glEnd();
	glPopMatrix();

}
void mouseButton(int btn, int state, int x, int y) {

	switch (btn)
	{
	case GLUT_LEFT_BUTTON:
		holdGun(0, MACHINE, state == GLUT_DOWN);
		break;
	case GLUT_RIGHT_BUTTON:
		holdGun(0, LASER, state == GLUT_DOWN);
		break;
	}

};
void drawAxis()
{
	//drawZline();
	//drawYline();
	//drawXline();

}
void initRendering()
{
	glEnable(GL_DEPTH_TEST);
	glShadeModel(GL_SMOOTH);
	setupLighting();
}

void drawInGameMenu();