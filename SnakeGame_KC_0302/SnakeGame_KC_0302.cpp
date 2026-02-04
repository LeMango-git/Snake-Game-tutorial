#include <iostream>
#include<raylib.h>
#include <deque>
#include <raymath.h>

using namespace std;

Color green = { 173,204, 96, 255 };
Color darkGreen = { 43, 51, 24, 255 };

// grid settings
int cellSize = 30;
int cellCount = 25;
int offset = 75;

double lastUpdateTime = 0;

bool ElementInDeque(Vector2 element, deque<Vector2> deque)
{
	for (unsigned int i = 0; i < deque.size(); i++)
	{
		if (Vector2Equals(deque[i], element))
		{
			return true;
		}
	}
	return false;
}

bool eventTriggered(double interval)
{
	double currentTime = GetTime();
	if (currentTime - lastUpdateTime >= interval)
	{
		lastUpdateTime = currentTime;
		return true;
	}
	return false;
}

								////// Snake Class /////////////
class Snake
{
public:
	deque<Vector2> body = { Vector2{6,9}, Vector2{5,9}, Vector2{4,9} };

	Vector2 direction = { 1, 0 };		// moving right initially
	bool addSegment = false;

	void Draw()
	{
		for (unsigned int i = 0; i < body.size(); i++)
		{
			float x = body[i].x;
			float y = body[i].y;
			Rectangle segment = Rectangle{ offset + x * cellSize, offset + y * cellSize, (float)cellSize, (float)cellSize };
			DrawRectangleRounded(segment, 0.5, 6, darkGreen);
		}
	}

	void Update()
	{
		body.push_front(Vector2Add(body[0], direction));
		if (addSegment == true)
		{
			addSegment = false;		// add segment if food is eaten
		}
		else
		{
			body.pop_back();									// remove the last segment
		}
	}

	void Reset()
	{
		body = { Vector2{6,9}, Vector2{5,9}, Vector2{4,9} };
		direction = { 1,0 };
	}
};

								///// Food Class ///////////
class Food 
{
public:
	Vector2 position;	
	Texture2D texture;
		
	Food(deque<Vector2> snakeBody)		// constructor
	{
		Image image = LoadImage("Graphics/food.png");		// load image from image source
		texture = LoadTextureFromImage(image);				// load image as texture
		UnloadImage(image);									   // unload the omgae after using it as a texture
		position = GenerateRandomPos(snakeBody); 					// generate random position for food
	}

	~Food() 	// destructor
	{
		UnloadTexture(texture);								// unload the texture when the object is destroyed
	}

	void Draw()
	{
		// draw the food on screen
		DrawTexture(texture, offset +  position.x * cellSize, offset + position.y * cellSize, WHITE);
	}

	Vector2 GenerateRandomCell()
	{
		// 25x25 cell size
		float x = GetRandomValue(0, cellCount - 1);
		float y = GetRandomValue(0, cellCount - 1);
		return Vector2{ x,y };
	}

	Vector2 GenerateRandomPos(deque<Vector2> snakeBody)
	{
		Vector2 position = GenerateRandomCell();
		while (ElementInDeque(position, snakeBody))
		{
			position = GenerateRandomCell();
		}
		return position;
	}
};

						//////////// Game class to manage game state/////////////
class Game
{
public:
	Snake snake = Snake();
	Food food = Food(snake.body);
	bool running = true; 
	int score = 0;
	Sound eatSound;
	Sound wallSound;

	// Sound design
	Game()
	{
		InitAudioDevice();
		eatSound = LoadSound("Sounds/eat.mp3");
		wallSound = LoadSound("Sounds/wall.mp3");
	}

	~Game()
	{
		UnloadSound(eatSound);
		UnloadSound(wallSound);
		CloseAudioDevice();
	}

	void Draw()
	{
		food.Draw();
		snake.Draw();

	}

	void Update()
	{
		if (running)
		{
			snake.Update();
			CheckCollisionWithFood();
			CheckCollisionWithEdges();
			CheckCollisionWithTail();
		}
	}

	void CheckCollisionWithFood()
	{
		if (Vector2Equals(snake.body[0], food.position))
		{
			food.position = food.GenerateRandomPos(snake.body);
			snake.addSegment = true;
			score++;
			PlaySound(eatSound);
		}
	}

	void CheckCollisionWithEdges()
	{
		if (snake.body[0].x == cellCount || snake.body[0].x == -1)
		{
			GameOver();
		}
		if (snake.body[0].y == cellCount || snake.body[0].y == -1)
		{
			GameOver();
		}
	}

	void GameOver()
	{
		snake.Reset();
		food.position = food.GenerateRandomPos(snake.body);
		running = false;
		score = 0;
		PlaySound(wallSound);
	}

	void CheckCollisionWithTail()
	{
		deque<Vector2> headlessBody = snake.body;
		headlessBody.pop_front();
		if (ElementInDeque(snake.body[0], headlessBody))
		{
			GameOver();
		}

	}
};

int main()
{
	cout << "Starting the game..." << endl;
	InitWindow(2* offset + cellSize*cellCount, 2 * offset + cellSize * cellCount, "Retro Snake");	// initializes the window, dimensions defined here
	SetTargetFPS(60);														// define the fps so that the game doesnt run as fast as it can

	Game game = Game();													// create a game object
	
	while (WindowShouldClose() == false) 
	{
		BeginDrawing();														// start drawing

		if (eventTriggered(0.2))
		{
			game.Update();													// update the snake position every 0.2 seconds
		}
		
		////// Input Handling /////
		if (IsKeyPressed(KEY_W) && game.snake.direction.y != 1 || IsKeyPressed(KEY_UP) && game.snake.direction.y != 1 )
		{
			game.snake.direction = { 0, -1 }; 								// move up
			game.running = true;
		}
		
		if (IsKeyPressed(KEY_S) && game.snake.direction.y != -1 || IsKeyPressed(KEY_DOWN) && game.snake.direction.y != -1)
		{
			game.snake.direction = { 0, 1 }; 								// move down
			game.running = true;

		}
		
		if (IsKeyPressed(KEY_A) && game.snake.direction.x != 1 || IsKeyPressed(KEY_LEFT) && game.snake.direction.x != 1)
		{
			game.snake.direction = { -1, 0 }; 								// move left
			game.running = true;


		}
		
		if (IsKeyPressed(KEY_D) && game.snake.direction.x != -1 || IsKeyPressed(KEY_RIGHT) && game.snake.direction.x != -1)
		{
			game.snake.direction = { 1, 0 }; 								// move right
			game.running = true;

		}

		///////// Drawing /////////
		ClearBackground(green);
		DrawRectangleLinesEx(Rectangle{(float)offset-5, (float)offset-5, (float)cellSize * cellCount+10, (float)cellSize * cellCount + 10}, 5, darkGreen);
		DrawText("Retro Snake", offset - 5, 20, 40, darkGreen);
		DrawText(TextFormat("%i", game.score), offset - 5, offset + cellSize * cellCount + 10, 40, darkGreen); 
		game.Draw();

		EndDrawing();
	}
	CloseWindow();															// closes the window
	return 0;
}

// Event handling
// Update the postions 
// draw the objects