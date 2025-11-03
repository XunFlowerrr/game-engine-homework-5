#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learnopengl/filesystem.h>
#include <learnopengl/shader_m.h>
#include <learnopengl/camera.h>
#include <learnopengl/animator.h>
#include <learnopengl/model_animation.h>

#include <iostream>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);

// settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// camera
Camera camera(glm::vec3(0.0f, 2.0f, 5.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
float cameraDistance = 3.0f; // Distance behind character
float cameraHeight = 0.01f;   // Height above character (lowered for better cat view)
float cameraAngle = 0.0f;    // Horizontal angle offset

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// character control
glm::vec3 characterPosition(0.0f, 0.0f, 0.0f);
float characterRotation = 0.0f;
float characterSpeed = 2.0f;
float rotationSpeed = 120.0f; // degrees per second

// animation state
bool isMoving = false;
bool isJumping = false;
float jumpTime = 0.0f;
float jumpHeight = 1.0f;
float jumpDuration = 0.8f;

int main()
{
    // glfw: initialize and configure
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "HW4 - Playable Character Animation", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // tell GLFW to capture our mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glad: load all OpenGL function pointers
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // tell stb_image.h to flip loaded texture's on the y-axis (before loading model).
    stbi_set_flip_vertically_on_load(true);

    // configure global opengl state
    glEnable(GL_DEPTH_TEST);

    // build and compile shaders
    Shader ourShader("anim_model.vs", "anim_model.fs");

    // load models
    Model ourModel(FileSystem::getPath("resources/objects/cat/cat.dae"));
    Animation catAnimation(FileSystem::getPath("resources/objects/cat/cat.dae"), &ourModel);
    Animator animator(&catAnimation);

    // Print controls
    std::cout << "========== CONTROLS ==========" << std::endl;
    std::cout << "W/S - Move Forward/Backward" << std::endl;
    std::cout << "A/D - Rotate Left/Right" << std::endl;
    std::cout << "SPACE - Jump" << std::endl;
    std::cout << "Q/E - Rotate Camera Left/Right" << std::endl;
    std::cout << "Mouse Wheel - Zoom In/Out" << std::endl;
    std::cout << "ESC - Exit" << std::endl;
    std::cout << "=============================" << std::endl;

    // render loop
    while (!glfwWindowShouldClose(window))
    {
        // per-frame time logic
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        processInput(window);

        // update animation
        if (isMoving)
        {
            animator.UpdateAnimation(deltaTime * 2.0f); // Speed up animation when moving
        }
        else
        {
            animator.UpdateAnimation(deltaTime * 0.5f); // Slow idle animation
        }

        // update jump animation
        if (isJumping)
        {
            jumpTime += deltaTime;
            if (jumpTime >= jumpDuration)
            {
                jumpTime = 0.0f;
                isJumping = false;
            }
        }

        // Update camera to follow character (third-person view)
        float totalRotation = characterRotation + cameraAngle;
        float radians = glm::radians(totalRotation);

        glm::vec3 cameraOffset;
        cameraOffset.x = -sin(radians) * cameraDistance;
        cameraOffset.y = cameraHeight;
        cameraOffset.z = -cos(radians) * cameraDistance;

        glm::vec3 cameraPos = characterPosition + cameraOffset;
        glm::vec3 targetPos = characterPosition + glm::vec3(0.0f, 1.0f, 0.0f);

        // Update camera position and orientation
        camera.Position = cameraPos;
        glm::vec3 direction = glm::normalize(targetPos - cameraPos);
        camera.Front = direction;
        camera.Right = glm::normalize(glm::cross(direction, glm::vec3(0.0f, 1.0f, 0.0f)));
        camera.Up = glm::normalize(glm::cross(camera.Right, camera.Front));

        // render
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // enable shader
        ourShader.use();

        // view/projection transformations
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();
        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        // set bone matrices
        auto transforms = animator.GetFinalBoneMatrices();
        for (int i = 0; i < transforms.size(); ++i)
            ourShader.setMat4("finalBonesMatrices[" + std::to_string(i) + "]", transforms[i]);

        // render the character
        glm::mat4 model = glm::mat4(1.0f);

        // apply character position
        model = glm::translate(model, characterPosition);

        // apply jump height
        if (isJumping)
        {
            float jumpProgress = jumpTime / jumpDuration;
            float height = sin(jumpProgress * glm::pi<float>()) * jumpHeight;
            model = glm::translate(model, glm::vec3(0.0f, height, 0.0f));
        }

        // apply character rotation
        model = glm::rotate(model, glm::radians(characterRotation), glm::vec3(0.0f, 1.0f, 0.0f));

        // scale and position the model
        model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.5f, 0.5f, 0.5f));

        ourShader.setMat4("model", model);
        ourModel.Draw(ourShader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // glfw: terminate, clearing all previously allocated GLFW resources
    glfwTerminate();
    return 0;
}

// process all input
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // camera rotation around character
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
    {
        cameraAngle += 90.0f * deltaTime; // Rotate camera left
        if (cameraAngle > 360.0f)
            cameraAngle -= 360.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
    {
        cameraAngle -= 90.0f * deltaTime; // Rotate camera right
        if (cameraAngle < 0.0f)
            cameraAngle += 360.0f;
    }

    // character movement
    isMoving = false;

    // Forward/Backward movement
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
        float radians = glm::radians(characterRotation);
        characterPosition.x += sin(radians) * characterSpeed * deltaTime;
        characterPosition.z += cos(radians) * characterSpeed * deltaTime;
        isMoving = true;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        float radians = glm::radians(characterRotation);
        characterPosition.x -= sin(radians) * characterSpeed * deltaTime;
        characterPosition.z -= cos(radians) * characterSpeed * deltaTime;
        isMoving = true;
    }

    // Rotation
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
        characterRotation += rotationSpeed * deltaTime;
        if (characterRotation > 360.0f)
            characterRotation -= 360.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
        characterRotation -= rotationSpeed * deltaTime;
        if (characterRotation < 0.0f)
            characterRotation += 360.0f;
    }

    // Jump
    static bool spacePressed = false;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && !spacePressed)
    {
        if (!isJumping)
        {
            isJumping = true;
            jumpTime = 0.0f;
        }
        spacePressed = true;
    }
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE)
    {
        spacePressed = false;
    }
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// glfw: whenever the mouse moves, this callback is called
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    // Rotate camera around character with mouse
    cameraAngle -= xoffset * 0.1f;
    if (cameraAngle > 360.0f)
        cameraAngle -= 360.0f;
    if (cameraAngle < 0.0f)
        cameraAngle += 360.0f;

    // Adjust camera height with mouse (optional)
    cameraHeight += yoffset * 0.01f;
    cameraHeight = glm::clamp(cameraHeight, 0.5f, 5.0f);
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    // Zoom in/out by adjusting camera distance
    cameraDistance -= (float)yoffset * 0.5f;
    cameraDistance = glm::clamp(cameraDistance, 1.0f, 10.0f);
}
