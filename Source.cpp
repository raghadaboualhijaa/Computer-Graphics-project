#include <iostream>

#define STB_IMAGE_IMPLEMENTATION 
#include "stb_image.h"

#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>

 
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;


float playerX = 0.0f;
float playerY = 0.0f;

bool upPressedLast = false;
bool downPressedLast = false;
bool leftPressedLast = false;
bool rightPressedLast = false;
double levelTransitionTime = 0.0; 
bool grid[10][10] = { false };

int currentLevel = 1;         
double currentBufferTime = 35.0;
bool gameStarted = false;
double startTime = 0.0;
bool gameEnded = false;
bool hasWon = false;
bool level2Started = false;
bool waitingForKeyRelease = false; 

void updateGridPosition(float x, float y) {
	if (gameEnded) return;

	int col = static_cast<int>((x + 1.0f + 0.001f) / 0.2f);
	int row = static_cast<int>((y + 1.0f + 0.001f) / 0.2f);

	if (col >= 0 && col < 10 && row >= 0 && row < 10) { 
		grid[row][col] = true;
	}
}

bool checkWinCondition() {
	for (int row = 0; row < 10; row++) {
		for (int col = 0; col < 10; col++) {
			if (!grid[row][col]) {
				return false;
			}
		}
	}
	return true;
}

//    Vertex Shader
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec2 aTexCoord;\n"
"out vec2 TexCoord;\n"
"uniform vec2 uPlayerPos;\n"
"uniform vec2 uGridPos;\n"
"uniform bool uIsPlayer;\n"
"void main()\n"
"{\n"
"   vec4 finalPos;\n"
"   if(uIsPlayer) {\n"

"       finalPos = vec4(aPos.x + uPlayerPos.x, aPos.y + uPlayerPos.y, aPos.z, 1.0);\n"
"       TexCoord = aTexCoord;\n"
"   } else {\n"

"       finalPos = vec4(aPos.x + uGridPos.x, aPos.y + uGridPos.y, aPos.z, 1.0);\n"
"       TexCoord = (finalPos.xy + vec2(1.0)) / 2.0;\n"
"   }\n"
"   gl_Position = finalPos;\n"
"}\n";

//  Fragment Shader
const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec2 TexCoord;\n"
"uniform sampler2D ourTexture;\n"
"uniform bool uIsPlayer;\n"
"uniform bool uIsCleared;\n"
"uniform bool uGameEnded;\n"
"uniform bool uHasWon;\n"
"void main()\n"
"{\n"
"   if(uIsPlayer) {\n"
"       FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f);\n"
"   } else {\n"
"       if(uGameEnded) {\n"
"           if(uHasWon) {\n"
"               FragColor = texture(ourTexture, TexCoord);\n"
"           } else {\n"
"               FragColor = vec4(0.6f, 0.0f, 0.0f, 1.0f);\n"  
"           }\n"
"       } else {\n"
"           if(uIsCleared) {\n"
"               FragColor = texture(ourTexture, TexCoord);\n"
"           } else {\n"
"               FragColor = vec4(0.15f, 0.15f, 0.15f, 1.0f);\n" 
"           }\n"
"       }\n"
"   }\n"
"}\n";

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	
	glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window)
{
	
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);

	if (gameEnded) return;

	float step = 0.2f; 
	bool moved = false;

	if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
	{
		if (!upPressedLast) 
		{
			playerY += step; upPressedLast = true; moved = true;
		}
	}
	else { upPressedLast = false; }

	if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
	{
		if (!downPressedLast) { playerY -= step; downPressedLast = true; moved = true; }
	}
	else { downPressedLast = false; }

	if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
	{
		if (!leftPressedLast) { playerX -= step; leftPressedLast = true; moved = true; }
	}
	else { leftPressedLast = false; }

	if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
	{
		if (!rightPressedLast) { playerX += step; rightPressedLast = true; moved = true; }
	}
	else { rightPressedLast = false; }

	if (currentLevel == 2 && !level2Started) {
		
		if (waitingForKeyRelease) {
			if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_RELEASE &&
				glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_RELEASE &&
				glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_RELEASE &&
				glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_RELEASE)
			{
				waitingForKeyRelease = false;
				std::cout << " -> Keyboard Ready! Press any arrow to start Level 2.\n";
			}
		}
		else {
			if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS ||
				glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS ||
				glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS ||
				glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
			{
				level2Started = true;
				gameStarted = true;
				startTime = glfwGetTime();
				std::cout << "\n -> LEVEL 2 STARTED! GO GO GO!\n";
			}
		}
	}
	if (moved && !gameStarted) {
		gameStarted = true;
		startTime = glfwGetTime();
		std::cout << "\n>>> GAME STARTED! TIMER IS RUNNING... <<<\n\n";
	}

	if (playerX > 0.8f)  playerX = 0.8f;
	if (playerX < -1.0f) playerX = -1.0f;
	if (playerY > 0.8f)  playerY = 0.8f;
	if (playerY < -1.0f) playerY = -1.0f;

	updateGridPosition(playerX, playerY);
}

unsigned int loadTexture(const char* filename) {
	unsigned int texture;
	glGenTextures(1, &texture); 
	glBindTexture(GL_TEXTURE_2D, texture);

	int width, height, nrChannels;
	stbi_set_flip_vertically_on_load(true); 
	unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);

	if (data) {
		GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
		glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else {
		std::cout << "Failed to load texture" << std::endl;
	}
	stbi_image_free(data);
	return texture;
}

int main()
{
	
	glfwInit();

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, " Timer starts on move", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);

	
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK)
	{
		std::cout << "Failed to initialize GLEW" << std::endl;
		return -1;
	} 
	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
	glCompileShader(vertexShader);

	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
	glCompileShader(fragmentShader);

	unsigned int shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	float vertices[] = {
		 0.2f,  0.2f, 0.0f,  1.0f, 1.0f,
		 0.2f,  0.0f, 0.0f,  1.0f, 0.0f,
		 0.0f,  0.0f, 0.0f,  0.0f, 0.0f,
		 0.0f,  0.2f, 0.0f,  0.0f, 1.0f,
	};
	unsigned int indices[] = {
		0, 1, 3,
		1, 2, 3
	};
	
	unsigned int VBO, VAO, EBO;
	glGenVertexArrays(1, &VAO); 
	glGenBuffers(1, &VBO); 
	glGenBuffers(1, &EBO);
	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	glBindVertexArray(0);

	updateGridPosition(playerX, playerY);
	unsigned int texture1 = loadTexture("image2.png");

	double lastLogTime = 0.0;
	std::cout << "==================================================\n";
	std::cout << "READY! Press ANY Arrow key to START.\n";
	std::cout << "==================================================\n";

	while (!glfwWindowShouldClose(window))
	{
		double currentTime = glfwGetTime();
		double timeRemaining = currentBufferTime;

		if (gameStarted && !gameEnded) {
			if (currentLevel == 1 || (currentLevel == 2 && level2Started)) {
				timeRemaining = currentBufferTime - (currentTime - startTime);
			}
		}
		if (gameStarted && !gameEnded && currentTime - lastLogTime >= 1.0) {
			std::cout << "Level " << currentLevel << " - Time Remaining: " << (int)timeRemaining << "s\n";
			lastLogTime = currentTime;
		}

		processInput(window);

		if (gameStarted && !gameEnded) {
			if (checkWinCondition()) {
				if (currentLevel == 1) {
					currentLevel = 2;
					currentBufferTime = 26.0; 
					level2Started = false;
					gameStarted = false;
					waitingForKeyRelease = true;
					levelTransitionTime = glfwGetTime();

					playerX = 0.0f;
					playerY = 0.0f;

					for (int r = 0; r < 10; r++) {
						for (int c = 0; c < 10; c++) {
							grid[r][c] = false;
						}
					}

					 bool upPressedLast = false;
					 bool downPressedLast = false;
					 bool leftPressedLast = false;
					 bool rightPressedLast = false;

					std::cout << "\n=========================================\n";
					std::cout << " LEVEL 1 CLEARED! RELEASE AND PRESS ANY ARROW FOR LEVEL 2...\n";
					std::cout << "=========================================\n";
				}
				else if (currentLevel == 2) {
					gameEnded = true;
					hasWon = true;
					std::cout << "\n=========================================\n";
					std::cout << "CONGRATULATIONS! YOU BEAT THE WHOLE GAME! \n";
					std::cout << "=========================================\n";
				}
			}
		}
		if (gameStarted && !gameEnded && timeRemaining <= 0) {
			gameEnded = true;
			hasWon = false;
			std::cout << "\n===============================\n";
			std::cout << "GAME OVER! TIME IS UP! \n";
			std::cout << "===============================\n";
		}
	
		glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
		
		glClear(GL_COLOR_BUFFER_BIT);
		
		glUseProgram(shaderProgram);
		
		int isPlayerLoc = glGetUniformLocation(shaderProgram, "uIsPlayer");
		int isClearedLoc = glGetUniformLocation(shaderProgram, "uIsCleared");
		int gridPosLoc = glGetUniformLocation(shaderProgram, "uGridPos");
		int playerPosLoc = glGetUniformLocation(shaderProgram, "uPlayerPos");

		glUniform1i(glGetUniformLocation(shaderProgram, "uGameEnded"), gameEnded);
		glUniform1i(glGetUniformLocation(shaderProgram, "uHasWon"), hasWon);

		glBindVertexArray(VAO);
		glUniform1i(isPlayerLoc, false);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture1);
		glUniform1i(glGetUniformLocation(shaderProgram, "ourTexture"), 0);

		for (int row = 0; row < 10; row++) {
			for (int col = 0; col < 10; col++) {
				float gridX = -1.0f + (col * 0.2f);
				float gridY = -1.0f + (row * 0.2f);

				glUniform2f(gridPosLoc, gridX, gridY);
			    glUniform1i(isClearedLoc, grid[row][col]);

				glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
			}
		}
		if (!gameEnded ) {
			glUniform1i(isPlayerLoc, true);
			glUniform2f(playerPosLoc, playerX, playerY);
			glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
		}

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteBuffers(1, &EBO);
	glDeleteProgram(shaderProgram);

	glfwTerminate();

	return 0;
}