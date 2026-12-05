#ifndef TRIANGLE_H
#define TRIANGLE_H
#include "Vec3.h"
#include "Ray.h"
#include "Plane.h"

struct RayTriangleIntersection{
    bool intersectionExists;
    float t;
    float w0,w1,w2;
    unsigned int tIndex;
    Vec3 intersection;
    Vec3 normal;
    Vec3 interpolatedNormal;
    float interpolatedU, interpolatedV;
};

class Triangle {
private:
    Vec3 m_c[3] , m_normal;
    float area;
public:
    Triangle() {}

    Triangle( Vec3 const & c0 , Vec3 const & c1 , Vec3 const & c2 ) {
        m_c[0] = c0;
        m_c[1] = c1;
        m_c[2] = c2;
        updateAreaAndNormal();
    }

    void updateAreaAndNormal() {
        Vec3 nNotNormalized = Vec3::cross( m_c[1] - m_c[0] , m_c[2] - m_c[0] );
        float norm = nNotNormalized.length();
        m_normal = nNotNormalized / norm;
        area = norm / 2.f;
    }

    void setC0( Vec3 const & c0 ) { m_c[0] = c0; } // remember to update the area and normal afterwards!
    void setC1( Vec3 const & c1 ) { m_c[1] = c1; } // remember to update the area and normal afterwards!
    void setC2( Vec3 const & c2 ) { m_c[2] = c2; } // remember to update the area and normal afterwards!

    Vec3 const & normal() const { return m_normal; }

    Vec3 projectOnSupportPlane( Vec3 const & p ) const {
        Vec3 result;
        //TODO completer
        return result;
    }

    float squareDistanceToSupportPlane( Vec3 const & p ) const {
        float result;
        //TODO completer
        return result;
    }

    float distanceToSupportPlane( Vec3 const & p ) const { return sqrt( squareDistanceToSupportPlane(p) ); }

    bool isParallelTo( Line const & L ) const {
        
        float epsilon = 1e-6f;
        float DdotN = Vec3::dot(L.direction(), m_normal); 
        
        return (fabs(DdotN) < epsilon);
    }

    float getIntersectionWithSupportPlane( Line const & L ) const {
        // you should check first that the line is not parallel to the plane!
        Vec3 c0 = m_c[0];
        Vec3 O = L.origin();
        Vec3 D = L.direction();
        Vec3 N = m_normal;

        float t = Vec3::dot( N , c0 - O ) / Vec3::dot( N , D );
        
        return t;
    }

    void computeBarycentricCoordinates( Vec3 const & p , float & u0 , float & u1 , float & u2 ) const {
    
        // Vecteurs du triangle
        Vec3 v0 = m_c[1] - m_c[0];
        Vec3 v1 = m_c[2] - m_c[0];
        Vec3 v2 = p  - m_c[0];

        // Produits scalaires
        float d00 = Vec3::dot(v0, v0);
        float d01 = Vec3::dot(v0, v1);
        float d11 = Vec3::dot(v1, v1);
        float d20 = Vec3::dot(v2, v0);
        float d21 = Vec3::dot(v2, v1);

        // Déterminant
        float denom = d00 * d11 - d01 * d01;

        // Coordonnées barycentriques (u1 = u, u2 = v)
        u1 = (d11 * d20 - d01 * d21) / denom;
        u2 = (d00 * d21 - d01 * d20) / denom;

        // u0 = 1 - u1 - u2
        u0 = 1.0f - u1 - u2;
    }

    RayTriangleIntersection getIntersection( Ray const & ray ) const {

        const float epsilon = 1e-6f;
        RayTriangleIntersection result;
        result.intersectionExists = false;
        
        // 1) Check that the ray is not parallel to the triangle:
        if (isParallelTo(ray)) {
            return result;
        }

        // 2) Check that the triangle is "in front of" the ray:
        float t = getIntersectionWithSupportPlane(ray);
        if (t <= epsilon) {
            return result;
        }
        Vec3 intersectionPoint = ray.origin() + ray.direction() * t;

        // 3) Check that the intersection point is inside the triangle:
        float w0, w1, w2;
        computeBarycentricCoordinates(intersectionPoint, w0, w1, w2);
        if ((w0 < -epsilon) || (w1 < -epsilon) || (w2 < -epsilon)) {
            return result;
        } else if (w0 > 1.f + epsilon || w1 > 1.f + epsilon || w2 > 1.f + epsilon) {
            return result;
        }

        // 4) Finally, if all conditions were met, then there is an intersection! :
        result.intersectionExists = true;
        result.t = t;
        result.w0 = w0;
        result.w1 = w1;
        result.w2 = w2;
        result.tIndex = 0; // Not used for rays
        result.intersection = intersectionPoint;
        Vec3 n = m_normal;
        n.normalize();
        result.normal = n;

        return result;
    }
};
#endif
