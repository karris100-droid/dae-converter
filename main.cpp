#include <iostream>
#include <fstream>
#include <string>
#include <charconv>
#include <vector>
#include "tinyxml2.h"
#include "data.hpp"

using namespace tinyxml2;

void parseNums(const char* input, Vec3* buffer){
    const char* ptr = input;
    const char* end = strlen(input) + ptr;

    int counter = 0;

    while (ptr < end){
        Vec3 toAppend;
        float xyz[3];

        for (int i = 0; i < 3; i++){
            auto [next, ec] = std::from_chars(ptr, end, xyz[i]);
            ptr = next; // points to the whitespace
            ptr++;
        }

        toAppend.x = xyz[0];
        toAppend.y = xyz[1];
        toAppend.z = xyz[2];

        buffer[counter] = toAppend;
        counter++;
    }
}

// overridden with vec2
void parseNums(const char* input, Vec2* buffer){
    const char* ptr = input;
    const char* end = strlen(input) + ptr;

    int counter = 0;

    while (ptr < end){
        Vec2 toAppend;
        float xyz[3];

        for (int i = 0; i < 2; i++){
            auto [next, ec] = std::from_chars(ptr, end, xyz[i]);
            ptr = next; // points to the whitespace
            ptr++;
        }

        toAppend.x = xyz[0];
        toAppend.y = xyz[1];

        buffer[counter] = toAppend;
        counter++;
    }
}

void parseNums(const char* input, short* buffer){
    const char* ptr = input;
    const char* end = strlen(input) + ptr;

    int counter = 0;

    while (ptr < end){
        short toAppend;

        auto [next, ec] = std::from_chars(ptr, end, toAppend);
        ptr = next; // points to the whitespace
        ptr++;

        buffer[counter] = toAppend;
        counter++;
    }
}

// identifier being the name of geometry plus desired array (Pos, Nrm, UV)
// DATA MUST BE FREED WITH delete[] !!!
char* getGeomSourceArray(char* sourceNameAttrib, XMLElement* meshElement){
    XMLElement* source = meshElement->FirstChildElement("source");

    std::cout << "Trying to find a source element with name: " << sourceNameAttrib << std::endl;

    while (source->Attribute("name", sourceNameAttrib) == NULL){
        // its the last element in the list but still in the loop
        // hence no vertexpos array has been defined
        if (meshElement->LastChildElement("source") == source){
            printf("Error! There is no source element with name %s ! \n", sourceNameAttrib);
            printf("Now exiting, no data has been produced. \n");
            exit(0);
        }

        XMLElement* nextSource = source->NextSiblingElement("source");
        source = nextSource;
    }

    std::cout << "The found source id tag is: " << source->Attribute("id") << std::endl;

    XMLElement* floatArray = source->FirstChildElement("float_array");

    const char* data = floatArray->GetText();

    char* toReturn = new char[strlen(data) + 1];

    strcpy(toReturn, data);

    return toReturn;
}

int getGeomVertCount(XMLElement* meshElement){
    XMLElement* accessor = meshElement->FirstChildElement("source")
     ->FirstChildElement("technique_common")
     ->FirstChildElement("accessor");

    std::cout << "Current geometry has a count of " << accessor->IntAttribute("count") << std::endl;

    return accessor->IntAttribute("count");
}



// returns a model struct containing vertices array, indexes array and total vertex count
Model* parseGeometry(XMLElement* geom){
    std::cout << "beginnging to parse geom" << std::endl;

    const char* nameAttr = geom->Attribute("name");

    char* vertPosAttr = new char[strlen(nameAttr) + strlen("Pos") + 1];
    strcpy(vertPosAttr, nameAttr);
    strcat(vertPosAttr, "Pos");
    char* vertNrmAttr = new char[strlen(nameAttr) + strlen("Nrm") + 1];
    strcpy(vertNrmAttr, nameAttr);
    strcat(vertNrmAttr, "Nrm");
    char* vertUVAttr = new char[strlen(nameAttr) + strlen("UV") + 1];
    strcpy(vertUVAttr, nameAttr);
    strcat(vertUVAttr, "UV");

    std::cout << "created identifiers" << std::endl;

    XMLElement* mesh = geom->FirstChildElement("mesh");

    std::cout << "Getting source arrays.. \n";

    char* vertPosText = getGeomSourceArray(vertPosAttr, mesh);
    char* vertNrmText = getGeomSourceArray(vertNrmAttr, mesh);
    char* vertUVText = getGeomSourceArray(vertUVAttr, mesh); // FREE THESE

    std::cout << "successfully parsed float arrays" << std::endl;

    int vertCount = getGeomVertCount(mesh);

    std::cout << "successfully got vert count " << vertCount << std::endl;

    std::cout << "Getting indices" << std::endl;

    XMLElement* triangles = mesh->FirstChildElement("triangles");
    int trianglesCount = triangles->IntAttribute("count");
    int indicesCount = trianglesCount * 3;

    const char* indicesText = triangles->FirstChildElement("p")->GetText();

    Vec3* verticesPos = new Vec3[vertCount]; // must free this
    Vec3* verticesNrm = new Vec3[vertCount];
    Vec2* verticesUV = new Vec2[vertCount];
    short* indices = new short[indicesCount];

    std::cout << "Parsing text to numbers" << std::endl;

    parseNums(vertPosText, verticesPos);
    parseNums(vertNrmText, verticesNrm);
    parseNums(vertUVText, verticesUV);
    parseNums(indicesText, indices);

    std::cout << "Done" << std::endl;

    // combine the arrays into vertex

    Vertex* vertices = new Vertex[vertCount];

    for (int i = 0; i < vertCount; i++){
        vertices[i].position = verticesPos[i];
        vertices[i].normal = verticesNrm[i];
        vertices[i].texCoord = verticesUV[i];
    }

    Model* model = new Model; // must be freed !!!

    model->indices = indices;
    model->indexCount = indicesCount;
    model->vertexCount = vertCount;
    model->vertices = vertices;

    return model;
}

int main(int argc, char *argsv[]){
    int pathLength = strlen("convert/") + strlen(argsv[1]) + strlen(".dae") + 1;
    char* path = new char[pathLength];

    sprintf(path, "convert/%s.dae", argsv[1]);

    std::cout << "Reading from: " << path << "\n";

    XMLDocument doc;

    XMLError result = doc.LoadFile(path);

    if (result != XML_SUCCESS){
        std::cout << "Couldn't load the file\n";
        exit(0);
    }

    std::cout << "Read the file successfully!\n";

    XMLElement* root = doc.FirstChildElement();

    const char* output = root->Value(); // that outputs the first element

    XMLElement* geom = root->FirstChildElement("library_geometries");

    int geometryCount = geom->ChildElementCount();

    XMLElement** geometries = new XMLElement*[geometryCount];
    Model** models = new Model*[geometryCount];

    // populating list of geometries

    std::cout << "Populating the list of geometries \n";

    if (geometryCount > 0){
        geometries[0] = geom->FirstChildElement("geometry");

        std::cout << geometries[0]->Attribute("id") << "\n";

        XMLElement* currentSibling = geometries[0];

        for (int i = 1; i < geometryCount; i++){
            if (!currentSibling) break;

            std::cout << "Getting other geometries";
            geometries[i] = currentSibling->NextSiblingElement("geometry");
            currentSibling = geometries[i];
        }
    }

    std::cout << "parsing the geometries" << std::endl;
    std::cout << "A count of " << geometryCount << " geometries" << std::endl;

    Model* model;
    std::cout << "Parsing geom" << std::endl;

    for (int i = 0; i < geometryCount; i++){
        model = parseGeometry(geometries[i]);
        models[i] = model;
    }

    delete[] path;

    std::cout << "writing to the file... \n";

    pathLength = strlen("converted/") + strlen(argsv[1]) + strlen(".bin") + 1;
    path = new char[pathLength];

    sprintf(path, "converted/%s.bin", argsv[1]);

    std::cout << "creating file" << std::endl;

    std::ofstream fileStream;
    fileStream.open(path, std::ios::out | std::ios::binary | std::ios::app);

    // writing vertex count
    fileStream.write((char*) &(model->vertexCount), sizeof(int));

    std::cout << "Written vertex count" << std::endl;

    // writing array of vertex
    fileStream.write((char*) model->vertices, sizeof(Vertex) * model->vertexCount);

    std::cout << "Written vertex array" << std::endl;

    // writing index count
    fileStream.write((char*) &model->indexCount, sizeof(int));

    std::cout << "Written index count" << std::endl;
    // writing indices array
    fileStream.write((char*) model->indices, sizeof(short) * model->indexCount);

    std::cout << "Written indices array" << std::endl;

    fileStream.close();

    std::cout << "Printing first 5 vertices" << std::endl;

    for (int i = model->vertexCount - 2; i < model->vertexCount; i++){
        Vec3 position = model->vertices[i].position;
        Vec3 normal = model->vertices[i].normal;
        Vec2 texcoord = model->vertices[i].texCoord;

        std::cout << "Number " << i << std::endl;
        std::cout << "Position: " << position.x << " "
        << position.y << " " << position.z << std::endl;

        std::cout << "Normal " << normal.x << " "
        << normal.y << " " << normal.z << std::endl;

        std::cout << "Texcoord " << texcoord.x << " "
        << texcoord.y << std::endl;
    }

    std::ifstream inputFileStream;

    inputFileStream.open(path, std::ios::in | std::ios::binary | std::ios::app);

    int test;

    inputFileStream.read((char*) &test, sizeof(int));

    std::cout << test << std::endl;

    inputFileStream.close();

    delete[] models;
}