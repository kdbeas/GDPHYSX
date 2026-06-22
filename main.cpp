#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <algorithm>

#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"

#include "P6/particle.h"
#include "P6/PhysicsWorld.h"
#include "P6/ContactResolver.h"
#include "P6/ParticleContact.h"
#include "P6/Rod.h"
#include "P6/ParticleLink.h"

using namespace std;
using namespace std::chrono_literals;

int main()
{
    constexpr std::chrono::nanoseconds timestep(16ms);

    if (!glfwInit())
        return -1;

    float windowWidth = 700;
    float windowHeight = 700;

    GLFWwindow* window = glfwCreateWindow(
        windowWidth,
        windowHeight,
        "Kaeden Tiu",
        NULL,
        NULL
    );

    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    gladLoadGL();

    glEnable(GL_DEPTH_TEST);

    std::fstream vertSrc("Shaders/sample.vert");

    std::stringstream vertBuff;
    vertBuff << vertSrc.rdbuf();

    std::string vertS = vertBuff.str();
    const char* v = vertS.c_str();

    std::fstream fragSrc("Shaders/sample.frag");

    std::stringstream fragBuff;
    fragBuff << fragSrc.rdbuf();

    std::string fragS = fragBuff.str();
    const char* f = fragS.c_str();

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(vertexShader, 1, &v, NULL);
    glCompileShader(vertexShader);

    GLuint fragShader = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(fragShader, 1, &f, NULL);
    glCompileShader(fragShader);

    GLuint shaderProg = glCreateProgram();

    glAttachShader(shaderProg, vertexShader);
    glAttachShader(shaderProg, fragShader);

    glLinkProgram(shaderProg);

    string path = "3D/sphere.obj";

    vector<tinyobj::shape_t> shapes;
    vector<tinyobj::material_t> material;

    tinyobj::attrib_t attributes;

    string warning;
    string error;

    bool success = tinyobj::LoadObj(
        &attributes,
        &shapes,
        &material,
        &warning,
        &error,
        path.c_str()
    );

    std::vector<GLfloat> fullVertexData;

    for (int i = 0; i < shapes[0].mesh.indices.size(); i++)
    {
        tinyobj::index_t vData =
            shapes[0].mesh.indices[i];

        fullVertexData.push_back(
            attributes.vertices[(vData.vertex_index * 3)]
        );

        fullVertexData.push_back(
            attributes.vertices[(vData.vertex_index * 3) + 1]
        );

        fullVertexData.push_back(
            attributes.vertices[(vData.vertex_index * 3) + 2]
        );

        fullVertexData.push_back(
            attributes.normals[(vData.normal_index * 3)]
        );

        fullVertexData.push_back(
            attributes.normals[(vData.normal_index * 3) + 1]
        );

        fullVertexData.push_back(
            attributes.normals[(vData.normal_index * 3) + 2]
        );

        fullVertexData.push_back(
            attributes.texcoords[(vData.texcoord_index * 2)]
        );

        fullVertexData.push_back(
            attributes.texcoords[(vData.texcoord_index * 2) + 1]
        );
    }

    GLuint VAO, VBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(GLfloat) * fullVertexData.size(),
        fullVertexData.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        8 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(0);

    GLintptr normalPtr = 3 * sizeof(float);

    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        8 * sizeof(float),
        (void*)normalPtr
    );

    glEnableVertexAttribArray(1);

    GLintptr uvPtr = 6 * sizeof(float);

    glVertexAttribPointer(
        2,
        2,
        GL_FLOAT,
        GL_FALSE,
        8 * sizeof(float),
        (void*)uvPtr
    );

    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // --- Rod line VAO/VBO (two points) ---
    GLuint rodVAO, rodVBO;
    glGenVertexArrays(1, &rodVAO);
    glGenBuffers(1, &rodVBO);

    glBindVertexArray(rodVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rodVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * 6, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glEnableVertexAttribArray(0);
    // we don't use normal/uv for the rod line; make sure attributes 1 and 2 are disabled for this VAO
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glBindVertexArray(0);

    glm::mat4 view = glm::mat4(1.0f);

    glm::mat4 projection = glm::ortho(
        0.0f,
        windowWidth,
        0.0f,
        windowHeight,
        -500.0f,
        500.0f
    );

    // Only use two particles for the rod
    std::vector<glm::vec3> sphereColors =
    {
        glm::vec3(1.f, 0.f, 1.f), // magenta
        glm::vec3(0.f, 1.f, 1.f)  // cyan
    };

    P6::PhysicsWorld pWorld = P6::PhysicsWorld();

    // Create two particles for the rod and add them to the world
    P6::Particle rodA;
    P6::Particle rodB;

    rodA.Position = glm::vec3(150.f, 500.f, 0.f);
    rodB.Position = glm::vec3(550.f, 500.f, 0.f);

    rodA.Velocity = glm::vec3(0.f);
    rodB.Velocity = glm::vec3(0.f);

    pWorld.AddParticle(&rodA);
    pWorld.AddParticle(&rodB);

    float elapsedTime = 0.f;

    using clock = std::chrono::high_resolution_clock;

    auto curr_time = clock::now();
    auto prev_time = curr_time;

    std::chrono::nanoseconds curr_ns(0);

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.f, 0.f, 0.f, 1.f);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        curr_time = clock::now();

        auto dur =
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                curr_time - prev_time
            );

        prev_time = curr_time;

        curr_ns += dur;

        while (curr_ns >= timestep)
        {
            constexpr float timestep_sec =
                timestep.count() / (float)(1E9);

            // advance elapsed time and update physics world
            elapsedTime += timestep_sec;
            pWorld.Update(timestep_sec);

            curr_ns -= timestep;
        }

        glUseProgram(shaderProg);

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProg, "view"),
            1,
            GL_FALSE,
            glm::value_ptr(view)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProg, "projection"),
            1,
            GL_FALSE,
            glm::value_ptr(projection)
        );

        GLint objectColorLoc =
            glGetUniformLocation(shaderProg, "color");

        glm::mat4 identity =
            glm::mat4(1.0f);

        std::vector<P6::Particle*> particles =
        {
            &rodA,
            &rodB
        };

        for (int i = 0; i < particles.size(); i++)
        {
            glUniform3fv(
                objectColorLoc,
                1,
                glm::value_ptr(sphereColors[i])
            );

            glm::mat4 transform =
                glm::translate(
                    identity,
                    particles[i]->Position
                );

            transform = glm::scale(
                transform,
                glm::vec3(10.0f)
            );

            glUniformMatrix4fv(
                glGetUniformLocation(shaderProg, "transform"),
                1,
                GL_FALSE,
                glm::value_ptr(transform)
            );

            glBindVertexArray(VAO);

            glDrawArrays(
                GL_TRIANGLES,
                0,
                fullVertexData.size() / 8
            );

            glBindVertexArray(0);
        }

        // Draw the rod as a line between rodA and rodB
        {
            GLfloat rodVerts[6] = {
                rodA.Position.x, rodA.Position.y, rodA.Position.z,
                rodB.Position.x, rodB.Position.y, rodB.Position.z
            };

            glBindBuffer(GL_ARRAY_BUFFER, rodVBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(rodVerts), rodVerts);

            // use a distinct color for the rod
            glUniform3fv(objectColorLoc, 1, glm::value_ptr(glm::vec3(0.2f, 0.9f, 0.2f)));
            // set identity transform for line vertices (already in world coords)
            glUniformMatrix4fv(glGetUniformLocation(shaderProg, "transform"), 1, GL_FALSE, glm::value_ptr(identity));

            glBindVertexArray(rodVAO);
            glLineWidth(4.0f);
            glDrawArrays(GL_LINES, 0, 2);
            glBindVertexArray(0);

            glBindBuffer(GL_ARRAY_BUFFER, 0);
        }
        // debug: print rod endpoint positions once per second
        static double debug_acc = 0.0;
        debug_acc += dur.count() / 1e9;
        if (debug_acc >= 1.0) {
            debug_acc = 0.0;
            std::cout << "rodA: (" << rodA.Position.x << ", " << rodA.Position.y << ", " << rodA.Position.z << ")\n";
            std::cout << "rodB: (" << rodB.Position.x << ", " << rodB.Position.y << ", " << rodB.Position.z << ")\n";
        }
        // (race ranking output removed for rod-only demo)

        glfwSwapBuffers(window);

        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);

    // cleanup rod resources
    glDeleteVertexArrays(1, &rodVAO);
    glDeleteBuffers(1, &rodVBO);

    glDeleteBuffers(1, &VBO);

    glfwTerminate();

    return 0;
}