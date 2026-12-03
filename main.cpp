// Предно колело: X е по пътя, Y е нагоре, Z е оста на главината.
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <stdexcept>
#include <vector>

using glm::vec2;
using glm::vec3;
using glm::mat4;
constexpr float pi = 3.14159265f, radiusMetres = 0.34f;
struct Vertex { vec3 position, normal, color; vec2 uv; };
using Mesh = std::vector<Vertex>;

void quad(Mesh& mesh, vec3 a, vec3 b, vec3 c, vec3 d, vec3 color,
          vec2 uvA={0,0}, vec2 uvB={1,0}, vec2 uvC={1,1}, vec2 uvD={0,1}) {
    vec3 n = glm::normalize(glm::cross(b-a,c-a));
    mesh.insert(mesh.end(), {{a,n,color,uvA},{b,n,color,uvB},{c,n,color,uvC},
                             {a,n,color,uvA},{c,n,color,uvC},{d,n,color,uvD}});
}

vec3 polar(float r, float a, float z) { return {r*std::cos(a),r*std::sin(a),z}; }

// Свързва две окръжности. От такива пояси се образуват гумата, джантата и главината.
void ring(Mesh& mesh, float r1,float z1,float r2,float z2,vec3 color) {
    constexpr int count=96;
    for(int i=0;i<count;i++) {
        float a=2*pi*i/count, b=2*pi*(i+1)/count;
        quad(mesh,polar(r1,a,z1),polar(r1,b,z1),polar(r2,b,z2),polar(r2,a,z2),color);
    }
}

Mesh makeWheel() {
    Mesh m;
    vec3 rubber(.17f,.185f,.20f), tread(.28f,.30f,.31f);
    vec3 alloy(.74f,.78f,.80f), darkMetal(.23f,.27f,.29f);
    ring(m,.95f,-.32f,.95f,.32f,rubber);
    for(float side : {-1.f,1.f}) {
        ring(m,.95f,.32f*side,.87f,.37f*side,rubber);
        ring(m,.87f,.37f*side,.64f,.37f*side,rubber);
        ring(m,.64f,.37f*side,.60f,.38f*side,alloy);
        ring(m,.60f,.38f*side,.57f,.32f*side,darkMetal);
        // Спирачен диск зад шестте спици.
        ring(m,.53f,.21f*side,.003f,.21f*side,darkMetal);
        for(int i=0;i<6;i++) {
            float a=i*pi/3;
            quad(m,polar(.15f,a-.45f,.38f*side),polar(.59f,a-.12f,.34f*side),
                   polar(.59f,a+.12f,.34f*side),polar(.15f,a+.45f,.38f*side),alloy);
        }
        ring(m,.19f,.37f*side,.16f,.41f*side,alloy);
        ring(m,.16f,.41f*side,.001f,.41f*side,darkMetal);
        // Два реда коси релефни блокове, всеки с лице и четири стени.
        for(int i=0;i<36;i++) {
            float a=2*pi*i/36;
            std::array<float,4> angles={a,a+.095f,a+.155f,a+.058f};
            std::array<float,4> widths={.015f,.015f,.325f,.325f};
            vec3 top[4],base[4];
            for(int j=0;j<4;j++) {
                top[j]=polar(1.f,angles[j],side*widths[j]);
                base[j]=polar(.947f,angles[j],side*widths[j]);
            }
            quad(m,top[0],top[1],top[2],top[3],tread);
            for(int j=0;j<4;j++) {
                int k=(j+1)%4;
                quad(m,base[j],base[k],top[k],top[j],rubber);
            }
        }
    }
    return m;
}

const char* vertexSource=R"(
#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 color;
layout(location=3) in vec2 uv;
uniform mat4 camera, model;
out vec3 N, tint;
out vec2 tex;
void main() {
    gl_Position=camera*model*vec4(position,1);
    N=mat3(model)*normal;
    tint=color;
    tex=uv;
})";
const char* fragmentSource=R"(
#version 330 core
in vec3 N, tint;
in vec2 tex;
uniform sampler2D grain;
uniform bool road, night;
uniform float offset;
out vec4 pixel;
void main() {
    vec2 uv=tex;
    if(road) uv.x+=offset;
    float noise=texture(grain,uv).r;
    vec3 base=tint;
    if(road && fract(uv.x*.5)<.53 && abs(uv.y-.82)<.045)
        base=vec3(.91,.84,.65);
    // Двустранно осветяване на тънките повърхности.
    float light=.52+.48*abs(dot(normalize(N),normalize(vec3(-.4,.8,.65))));
    vec3 lamp=night ? vec3(.50,.59,.76) : vec3(1);
    pixel=vec4(base*(.78+.37*noise)*light*lamp,1);
})";

GLuint shader(GLenum type,const char* source) {
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&source,nullptr); glCompileShader(id);
    GLint ok; glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok) { char log[1024]; glGetShaderInfoLog(id,sizeof log,nullptr,log); throw std::runtime_error(log); }
    return id;
}
GLuint program() {
    GLuint p=glCreateProgram(), vs=shader(GL_VERTEX_SHADER,vertexSource),
           fs=shader(GL_FRAGMENT_SHADER,fragmentSource);
    glAttachShader(p,vs); glAttachShader(p,fs); glLinkProgram(p);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint ok; glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok) { char log[1024]; glGetProgramInfoLog(p,sizeof log,nullptr,log); throw std::runtime_error(log); }
    return p;
}

// Повтаряема сива текстура за зърнест асфалт и повърхност на гумата.
GLuint makeTexture() {
    std::array<unsigned char,128*128> pixels;
    unsigned seed=17;
    for(auto& value:pixels) { seed=1664525u*seed+1013904223u; value=seed>>24; }
    GLuint id; glGenTextures(1,&id); glBindTexture(GL_TEXTURE_2D,id);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,128,128,0,GL_RED,GL_UNSIGNED_BYTE,pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    return id;
}

struct Controls { float speed=0, steer=0; bool night=false; };
void keyPress(GLFWwindow* window,int key,int,int action,int) {
    if(action!=GLFW_PRESS) return;
    auto& c=*static_cast<Controls*>(glfwGetWindowUserPointer(window));
    if(key==GLFW_KEY_N) c.night=!c.night;
    if(key==GLFW_KEY_C) c.steer=0;
    if(key==GLFW_KEY_SPACE) c.speed=0;
    if(key==GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window,true);
}

void run(GLFWwindow* window) {
    Mesh mesh=makeWheel();
    const int wheelCount=static_cast<int>(mesh.size());
    quad(mesh,{-12,-1,-5},{-12,-1,5},{12,-1,5},{12,-1,-5},{.42f,.45f,.46f},
         {-12,-5},{-12,5},{12,5},{12,-5});
    GLuint vao,vbo;
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,mesh.size()*sizeof(Vertex),mesh.data(),GL_STATIC_DRAW);
    const size_t offsets[]={offsetof(Vertex,position),offsetof(Vertex,normal),offsetof(Vertex,color),offsetof(Vertex,uv)};
    for(int i=0;i<4;i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,i==3?2:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsets[i]));
    }
    GLuint p=program(), texture=makeTexture();
    glUseProgram(p); glEnable(GL_DEPTH_TEST); glEnable(GL_MULTISAMPLE);
    const GLint camera=glGetUniformLocation(p,"camera"),model=glGetUniformLocation(p,"model"),
        road=glGetUniformLocation(p,"road"),night=glGetUniformLocation(p,"night"),
        offset=glGetUniformLocation(p,"offset");
    Controls c;
    glfwSetWindowUserPointer(window,&c); glfwSetKeyCallback(window,keyPress);
    auto down=[window](int key){ return glfwGetKey(window,key)==GLFW_PRESS; };
    const mat4 view=glm::lookAt(vec3(0,0,4),vec3(0),vec3(0,1,0));
    float spin=0, distance=0;
    double last=glfwGetTime(), lastTitle=-1;
    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        double now=glfwGetTime();
        float dt=static_cast<float>(std::min(now-last,.05)); last=now;
        c.speed=std::clamp(c.speed+8*dt*(down(GLFW_KEY_UP)-down(GLFW_KEY_DOWN)),0.f,30.f);
        if(down(GLFW_KEY_SPACE)) c.speed=0;
        c.steer=std::clamp(c.steer+60*dt*(down(GLFW_KEY_RIGHT)-down(GLFW_KEY_LEFT)),-38.f,38.f);
        float step=c.speed/3.6f*dt/radiusMetres; // разстояние в радиуси
        spin=std::fmod(spin+step,2*pi);
        distance=std::fmod(distance+step,2.f);
        int w,h; glfwGetFramebufferSize(window,&w,&h);
        if(w==0 || h==0) { glfwWaitEventsTimeout(.1); continue; }
        glViewport(0,0,w,h);
        vec3 sky=c.night ? vec3(.08f,.13f,.21f) : vec3(.72f,.84f,.88f);
        glClearColor(sky.r,sky.g,sky.b,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        float aspect=float(w)/h;
        float fov=2*std::atan(std::tan(glm::radians(20.f))/std::min(1.f,aspect));
        mat4 vp=glm::perspective(fov,aspect,.1f,30.f)*view;
        glUniformMatrix4fv(camera,1,GL_FALSE,glm::value_ptr(vp));
        glUniform1i(night,c.night); glUniform1f(offset,distance);
        mat4 identity(1);
        glUniform1i(road,true); glUniformMatrix4fv(model,1,GL_FALSE,glm::value_ptr(identity));
        glDrawArrays(GL_TRIANGLES,wheelCount,6);
        mat4 wheel=glm::rotate(identity,glm::radians(c.steer),vec3(0,1,0));
        wheel=glm::rotate(wheel,-spin,vec3(0,0,1));
        glUniform1i(road,false); glUniformMatrix4fv(model,1,GL_FALSE,glm::value_ptr(wheel));
        glDrawArrays(GL_TRIANGLES,0,wheelCount);
        if(now-lastTitle>.12) {
            char title[256];
            std::snprintf(title,sizeof title,"Предно колело | %s | %.1f км/ч | %.0f° | Стрелки: скорост и волан | C: изправи | N: ден/нощ | Интервал: стоп",
                          c.night?"Нощ":"Ден",c.speed,c.steer);
            glfwSetWindowTitle(window,title); lastTitle=now;
        }
        glfwSwapBuffers(window);
    }
    glDeleteTextures(1,&texture); glDeleteProgram(p);
    glDeleteBuffers(1,&vbo); glDeleteVertexArrays(1,&vao);
}

int main() {
    glfwSetErrorCallback([](int,const char* message){std::fprintf(stderr,"%s\n",message);});
    if(!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE); glfwWindowHint(GLFW_SAMPLES,4);
    GLFWwindow* window=glfwCreateWindow(960,600,"Front Wheel",nullptr,nullptr);
    if(!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window); glfwSwapInterval(1);
    int result=0;
    try {
        if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) throw std::runtime_error("OpenGL initialization failed");
        run(window);
    } catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); result=1; }
    glfwDestroyWindow(window); glfwTerminate(); return result;
}

