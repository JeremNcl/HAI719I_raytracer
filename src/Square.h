#ifndef SQUARE_H
#define SQUARE_H
#include "Vec3.h"
#include <vector>
#include "Mesh.h"
#include <cmath>

struct RaySquareIntersection{
    bool intersectionExists;
    float t;
    float u,v;
    Vec3 intersection;
    Vec3 normal;
};


class Square : public Mesh {
public:
    Vec3 m_normal;
    Vec3 m_bottom_left;
    Vec3 m_right_vector;
    Vec3 m_up_vector;

    Square() : Mesh() {}
    Square(Vec3 const & bottomLeft , Vec3 const & rightVector , Vec3 const & upVector , float width=1. , float height=1. ,
           float uMin = 0.f , float uMax = 1.f , float vMin = 0.f , float vMax = 1.f) : Mesh() {
        setQuad(bottomLeft, rightVector, upVector, width, height, uMin, uMax, vMin, vMax);
    }

    void setQuad( Vec3 const & bottomLeft , Vec3 const & rightVector , Vec3 const & upVector , float width=1. , float height=1. ,
                  float uMin = 0.f , float uMax = 1.f , float vMin = 0.f , float vMax = 1.f) {
        m_right_vector = rightVector;
        m_up_vector = upVector;
        m_normal = Vec3::cross(rightVector , upVector);
        m_bottom_left = bottomLeft;

        m_normal.normalize();
        m_right_vector.normalize();
        m_up_vector.normalize();

        m_right_vector = m_right_vector*width;
        m_up_vector = m_up_vector*height;

        vertices.clear();
        vertices.resize(4);
        vertices[0].position = bottomLeft;                                      vertices[0].u = uMin; vertices[0].v = vMin;
        vertices[1].position = bottomLeft + m_right_vector;                     vertices[1].u = uMax; vertices[1].v = vMin;
        vertices[2].position = bottomLeft + m_right_vector + m_up_vector;       vertices[2].u = uMax; vertices[2].v = vMax;
        vertices[3].position = bottomLeft + m_up_vector;                        vertices[3].u = uMin; vertices[3].v = vMax;
        vertices[0].normal = vertices[1].normal = vertices[2].normal = vertices[3].normal = m_normal;
        triangles.clear();
        triangles.resize(2);
        triangles[0][0] = 0;
        triangles[0][1] = 1;
        triangles[0][2] = 2;
        triangles[1][0] = 0;
        triangles[1][1] = 2;
        triangles[1][2] = 3;
    }

    RaySquareIntersection intersect(const Ray &ray) const {
        
        RaySquareIntersection intersection;
        intersection.intersectionExists = false;
        intersection.t = FLT_MAX;

        // Recalcul des positions, vecteurs et normal du carré après transformations
        Vec3 m_bottom_left = vertices[0].position;
        Vec3 m_right_vector = vertices[1].position - vertices[0].position;
        Vec3 m_up_vector = vertices[3].position - vertices[0].position;
        Vec3 m_normal = Vec3::cross(m_right_vector, m_up_vector);
        m_normal.normalize();
        // On force la normale à pointer vers l'intérieur du cube
        m_normal = -1 * m_normal;

        Vec3 rayOrig = ray.origin();
        Vec3 rayDir = ray.direction(); 
        rayDir.normalize();

        // On vérifie si le rayon est parallèle au plan du carré
        if (Vec3::dot(m_normal, rayDir) < 1e-6f) {
            return intersection; // Le rayon est parallèle au plan du carré
        }
        
        // Calcul de l'intersection avec le plan du carré
        float t = Vec3::dot(m_bottom_left - rayOrig, m_normal) / Vec3::dot(rayDir, m_normal);
        
        if (t < 1e-3f) {
            return intersection; // L'intersection est derrière l'origine du rayon
        }
        Vec3 intersectionPoint = rayOrig + t * rayDir;

        // Vérification si le point d'intersection est à l'intérieur du carré
        Vec3 intersectionToBottomLeft = intersectionPoint - m_bottom_left;
        float widthSquare = m_right_vector.squareLength();
        float heightSquare = m_up_vector.squareLength();
        float u = Vec3::dot(intersectionToBottomLeft, m_right_vector) / widthSquare;
        float v = Vec3::dot(intersectionToBottomLeft, m_up_vector) / heightSquare;
        // Si le point est à l'intérieur du carré
        if (u >= 0.f && u <= 1.f && v >= 0.f && v <= 1.f) {
            intersection.intersectionExists = true;
            intersection.t = t;
            intersection.u = u;
            intersection.v = v;
            intersection.intersection = intersectionPoint;
            intersection.normal = m_normal;
        }

        return intersection;
    }
};
#endif // SQUARE_H
