#ifndef SCENE_H
#define SCENE_H

#include <vector>
#include <string>
#include "Mesh.h"
#include "Sphere.h"
#include "Square.h"


#include <GL/glut.h>


enum LightType {
    LightType_Spherical,
    LightType_Quad
};


struct Light {
    Vec3 material;
    bool isInCamSpace;
    LightType type;

    Vec3 pos;
    float radius;

    Mesh quad;

    float powerCorrection;

    Light() : powerCorrection(1.0) {}

};


struct RaySceneIntersection{
    bool intersectionExists;
    unsigned int typeOfIntersectedObject;
    unsigned int objectIndex;
    float t;
    RayTriangleIntersection rayMeshIntersection;
    RaySphereIntersection raySphereIntersection;
    RaySquareIntersection raySquareIntersection;
    RaySceneIntersection() : intersectionExists(false) , t(FLT_MAX) {}
};


// Retourne un float aléatoire uniforme entre 0.0f et 1.0f
inline float rand01() {
    return rand() / (float) RAND_MAX;
}


class Scene {
    std::vector< Mesh > meshes;
    std::vector< Sphere > spheres;
    std::vector< Square > squares;
    std::vector< Light > lights;

public:

    Scene() {}


    /// ///////////// ///
    /// Draw function ///
    /// ///////////// ///

    void draw() {
        // iterer sur l'ensemble des objets, et faire leur rendu :
        for( unsigned int It = 0 ; It < meshes.size() ; ++It ) {
            Mesh const & mesh = meshes[It];
            mesh.draw();
        }
        for( unsigned int It = 0 ; It < spheres.size() ; ++It ) {
            Sphere const & sphere = spheres[It];
            sphere.draw();
        }
        for( unsigned int It = 0 ; It < squares.size() ; ++It ) {
            Square const & square = squares[It];
            square.draw();
        }
    }


    /// //////////////////////////// ///
    /// Shadow computation functions ///
    /// //////////////////////////// ///

    float lightingFactor(Vec3 const & point, Vec3 const & targetPos) {

        const float epsilon = 1e-4f;
        float result = 1.0f;

        Vec3 dir = targetPos - point;
        float distToTarget = dir.length();
        dir.normalize();

        Ray ray(point + dir * epsilon, dir);

        for (Square const & square : squares) {
            RaySquareIntersection inter = square.intersect(ray);
            if (inter.intersectionExists && inter.t > epsilon && inter.t < distToTarget) {
                if (square.material.type == Material_Glass)
                    result = 0.7f; // Ombre partielle pour les carrés en verre
                else
                    return 0.0f;
            }
        }

        for (Sphere const & sphere : spheres) {
            RaySphereIntersection inter = sphere.intersect(ray);
            if (inter.intersectionExists && inter.t > epsilon && inter.t < distToTarget) {
                if (sphere.material.type == Material_Glass)
                    result = 0.7f; // Ombre partielle pour les sphères en verre
                else
                    return 0.0f;
            }
        }

        for (Mesh const & mesh : meshes) {
            RayTriangleIntersection inter = mesh.intersect(ray);
            if (inter.intersectionExists && inter.t > epsilon && inter.t < distToTarget) {
                if (mesh.material.type == Material_Glass)
                    result = 0.7f; // Ombre partielle pour les maillages en verre
                else
                    return 0.0f;
            }
        }

        return result;
    }


    float softShadowFactor(Vec3 const & point, Light const & light, int N = 32) {

        // === SPHERICAL LIGHT ===
        if (light.type == LightType_Spherical) {

            float unblockedLight = 0;

            for (int i = 0; i < N; ++i) {

                // 1) Sampling uniforme dans le volume d'une sphère
                // On génère des coordonnées sphériques aléatoires
                float u = (i + rand01()) / float(N);   // u compris dans [i/N, (i+1)/N] -> stratified
                float v = rand01();
                float theta = 2.0f * M_PI * u;
                float phi = acos(2.0f * v - 1.0f);

                // Conversion des coordonnées sphériques en coordonnées cartésiennes
                Vec3 randDir(sin(phi)*cos(theta), sin(phi)*sin(theta), cos(phi));

                // Rayon aléatoire (cubic root pour distribution uniforme en volume)
                float r = light.radius * cbrt(rand01());

                // Position aléatoire dans le volume de la lumière
                Vec3 randomLightPos = light.pos + randDir * r;


                // 2) Test d'occlusion
                unblockedLight += lightingFactor(point, randomLightPos);
            }

            return unblockedLight / float(N);
        }

        // === QUAD LIGHT ===
        if (light.type == LightType_Quad) {

            const Vec3& v0 = light.quad.vertices[0].position;
            const Vec3& v1 = light.quad.vertices[1].position;
            const Vec3& v2 = light.quad.vertices[2].position;
            const Vec3& v3 = light.quad.vertices[3].position;

            float unblockedLight = 0;

            // On construit une grille SxS
            int S = int(std::sqrt(N));
            if (S < 1) S = 1;
            int totalSamples = S * S;

            for (int i = 0; i < S; i++) {
                for (int j = 0; j < S; j++) {

                    // Stratification : on prend un point dans la cellule (i,j)
                    float u = (i + rand01()) / S;
                    float v = (j + rand01()) / S;

                    // Interpolation bilinéaire sur le quad
                    Vec3 randomLightPos =
                        v0 * ((1-u)*(1-v)) +
                        v1 * (u*(1-v)) +
                        v2 * (u*v) +
                        v3 * ((1-u)*v);

                    unblockedLight += lightingFactor(point, randomLightPos);
                }
            }

            return unblockedLight / float(totalSamples);
        }

        // Type de lumière inconnu : 
        return 1.0f;
    }


    /// ///////////////////////////////// ///
    /// Intersection computation function ///
    /// ///////////////////////////////// ///

    RaySceneIntersection computeIntersection(Ray const & ray) {
        
        RaySceneIntersection result;
        result.intersectionExists = false;
        result.t = FLT_MAX;
        
        // Calcul des intersections de tous les squares de la scène
        unsigned int squareIndex = 0;
        for (Square square: squares) {

            RaySquareIntersection intersection = square.intersect(ray);
            if (intersection.intersectionExists && intersection.t < result.t) {
                result.intersectionExists = true;
                result.typeOfIntersectedObject = 1; // Square
                result.objectIndex = squareIndex;
                result.t = intersection.t;
                result.raySquareIntersection = intersection;
            }
            squareIndex++;
        }
        
        // Calcul des intersections de toutes les sphères de la scène
        unsigned int sphereIndex = 0;
        for (Sphere sphere: spheres) {
            
            RaySphereIntersection intersection = sphere.intersect(ray);
            if (intersection.intersectionExists && intersection.t < result.t) {
                result.intersectionExists = true;
                result.typeOfIntersectedObject = 0; // Sphere
                result.objectIndex = sphereIndex;
                result.t = intersection.t;
                result.raySphereIntersection = intersection;
            }
            sphereIndex++;
        }

        // Calcul des intersections de tous les meshes de la scène
        unsigned int meshIndex = 0;
        for (Mesh mesh: meshes) {
            RayTriangleIntersection intersection = mesh.intersect(ray);
            if (intersection.intersectionExists && intersection.t < result.t) {
                result.intersectionExists = true;
                result.typeOfIntersectedObject = 2; // Mesh
                result.objectIndex = meshIndex;
                result.t = intersection.t;
                result.rayMeshIntersection = intersection;
            }
            meshIndex++;
        }

        return result;
    }


    /// ///////////////////// ///
    /// Ray Tracing Functions ///
    /// ///////////////////// ///

    Vec3 rayTraceRecursive(Ray ray , int NRemainingBounces, int shadowResolution = 32) {
        
        const float epsilon = 1e-3f;
        Vec3 color = Vec3(0, 0, 0); // Couleur de fond (noir)

        if (NRemainingBounces == 0) {
            return color;
        }

        RaySceneIntersection raySceneIntersection = computeIntersection(ray);

        // === Verification de l'existence d'une intersection ===
        if (raySceneIntersection.intersectionExists) {
            
            Material material;
            Vec3 intersectionPoint;
            Vec3 N; // Vecteur normal au point d'intersection
            
            // = Sphere =
            if (raySceneIntersection.typeOfIntersectedObject == 0) { 
                Sphere sphere = spheres[raySceneIntersection.objectIndex];
                material = sphere.material;
                intersectionPoint = raySceneIntersection.raySphereIntersection.intersection;
                N = raySceneIntersection.raySphereIntersection.normal;
            } 
            
            // = Square =
            else if (raySceneIntersection.typeOfIntersectedObject == 1) { 
                Square square = squares[raySceneIntersection.objectIndex];
                material = square.material;
                intersectionPoint = raySceneIntersection.raySquareIntersection.intersection;
                N = raySceneIntersection.raySquareIntersection.normal;
            }

            // = Mesh =
            else if (raySceneIntersection.typeOfIntersectedObject == 2) { 
                Mesh mesh = meshes[raySceneIntersection.objectIndex];
                material = mesh.material;
                intersectionPoint = raySceneIntersection.rayMeshIntersection.intersection;
                N = raySceneIntersection.rayMeshIntersection.interpolatedNormal;
            }
            
            N.normalize();
            Vec3 naturalNormal = N;
            // Déclaration de I le rayon incident
            Vec3 I = ray.direction(); 
            I.normalize();
            // Orienter la normale vers l’opposé du rayon si nécessaire
            if (Vec3::dot(N, I) > 0.0f) {
                N = -N;
            }

            if (material.type == Material_Mirror) {

                // === Calcul du rayon réfléchi ===
                Vec3 R = I - 2.0f * Vec3::dot(I, N) * N; // Vecteur réfléchi
                R.normalize();

                Ray reflectedRay(intersectionPoint + N * epsilon, R); // Rayon réfléchi avec offset epsilon

                // === Appel récursif du ray tracing ===
                color = rayTraceRecursive(reflectedRay, NRemainingBounces - 1, shadowResolution);

            } else if (material.type == Material_Glass) {

                Vec3 Nn = N;
                float n1 = 1.0f;
                float n2 = material.index_medium;

                // Déterminer si l'on entre ou sort du matériau
                if (Vec3::dot(I, naturalNormal) > 0.0f) {
                    // On est sur la face de sortie
                    std::swap(n1, n2);
                }

                // === Réfraction ===
                float eta = n1 / n2;
                float cosi = -Vec3::dot(Nn, I); 
                float k = 1.0f - eta * eta * (1.0f - cosi * cosi);

                Vec3 refractedColor(0,0,0);
                float kr = 1.0f; // Par défaut : réflexion totale

                if (k >= 0.0f) {
                    // Calcul du vecteur T
                    Vec3 T = eta * I + (eta * cosi - sqrt(k)) * Nn;
                    T.normalize();
                    Ray refractedRay(intersectionPoint - Nn * epsilon, T);
                    refractedColor = rayTraceRecursive(refractedRay, NRemainingBounces - 1, shadowResolution);

                    // === Fresnel (Schlick) ===

                    float R0 = (n1 - n2) / (n1 + n2);
                    float R0square = R0 * R0;
                    
                    // Utiliser le bon cosinus selon Snell
                    float cos_theta = (n1 <= n2) ? cosi : -Vec3::dot(Nn, T);
                    kr = R0square + (1.0f - R0square) * pow(1.0f - cos_theta, 5);
                }

                // === Réflexion ===
                Vec3 R = I - 2.0f * Vec3::dot(I, Nn) * Nn;
                R.normalize();
                Ray reflectedRay(intersectionPoint + Nn * epsilon, R);
                Vec3 reflectedColor = rayTraceRecursive(reflectedRay, NRemainingBounces - 1, shadowResolution);

                float kt = 1.0f - kr;
                color = kr * reflectedColor + kt * refractedColor;

            } else {
                
                // === Calcul de l'intensité lumineuse ===
                // = Composante ambiante =
                Vec3 ambientLight(0.1f, 0.1f, 0.1f); //I_sa
                Vec3 ambient = Vec3::compProduct(ambientLight, material.ambient_material); // I_a = I_sa * K_a
                
                // = Composante diffuse et spéculaire =
                Vec3 diffuse = Vec3(0, 0, 0);
                Vec3 specular = Vec3(0, 0, 0);
                
                for (Light light : lights) {
                    // Vecteur allant du point d'intersection vers la source lumineuse
                    Vec3 L = light.pos - intersectionPoint;
                    L.normalize();

                    // = Calcul de la visibilité (soft shadows) =
                    float visibility = softShadowFactor(intersectionPoint, light, shadowResolution);
                    if (visibility <= 0.0f) continue;

                    // = Composante diffuse =
                    float LdotN = std::max(0.0f, Vec3::dot(L, N));
                    // I_d = I_sd * K_d * (L.N)
                    Vec3 diffuseContrib = Vec3::compProduct(light.material, material.diffuse_material) * LdotN; 
                    
                    // = Composante spéculaire =
                    Vec3 R = (2 * Vec3::dot(N, L) * N - L).normalize();
                    Vec3 V = (ray.origin() - intersectionPoint).normalize();
                    float RdotV = std::max(0.0f, Vec3::dot(R, V));
                    int n = material.shininess;
                    // I_s = I_ss * K_s * (R.V)^n
                    Vec3 specularContrib = Vec3::compProduct(light.material, material.specular_material) * pow(RdotV, n); 

                    // = Application de la visibilité =
                    diffuse += diffuseContrib * visibility;
                    specular += specularContrib * visibility;
                }

                // === Couleur finale ===
                color = ambient + diffuse + specular;
            }
        }
        
        color.clamp(0.0f, 1.0f);
        return color;
    }


    Vec3 rayTrace(Ray const & rayStart) {
        Vec3 color = rayTraceRecursive(rayStart , 10, 256);
        return color;
    }


    /// //////////////////////////////////// ///
    /// Setup functions for different scenes ///
    /// //////////////////////////////////// ///

    void setup_single_sphere() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }
        {
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(2., 0., 0.);
            s.m_radius = 2.f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3(1., 0., 0.);
            s.material.specular_material = Vec3(0.2, 0.2, 0.2);
            s.material.shininess = 20;
        }
    }

    void setup_single_square() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        {
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.build_arrays();
            s.material.diffuse_material = Vec3(0., 1., 0.);
            s.material.specular_material = Vec3(0.8,0.8,0.8);
            s.material.shininess = 20;
        }
    }

    void setup_cornell_box(){
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3( 0.0, 1.5, 0.0 );
            light.radius = 0.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        { //Back Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.build_arrays();
            s.material.ambient_material = Vec3(1., 1., 0.);
            s.material.diffuse_material = Vec3(1., 1., 0.);
            s.material.specular_material = Vec3(1., 1., 0.);
            s.material.shininess = 16;
        }

        { //Left Wall

            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.rotate_y(90);
            s.build_arrays();
            s.material.ambient_material = Vec3(1., 0., 0.);
            s.material.diffuse_material = Vec3(1., 0., 0.);
            s.material.specular_material = Vec3(1., 0., 0.);
            s.material.shininess = 16;
        }

        { //Right Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(-90);
            s.build_arrays();
            s.material.ambient_material = Vec3(0., 1., 0.);
            s.material.diffuse_material = Vec3(0., 1., 0.);
            s.material.specular_material = Vec3(0., 1., 0.);
            s.material.shininess = 16;
        }

        { //Floor
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(-90);
            s.build_arrays();
            s.material.ambient_material = Vec3(1., 1., 1.);
            s.material.diffuse_material = Vec3(1., 1., 1.);
            s.material.specular_material = Vec3(1., 1., 1.);
            s.material.shininess = 16;
        }

        { //Ceiling
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(90);
            s.build_arrays();
            s.material.ambient_material = Vec3(0., 0., 1.);
            s.material.diffuse_material = Vec3(0., 0., 1.);
            s.material.specular_material = Vec3(0., 0., 1.);
            s.material.shininess = 16;
        }

        { //Front Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(180);
            s.build_arrays();
            s.material.ambient_material = Vec3(0., 1., 1.);
            s.material.diffuse_material = Vec3(0., 1., 1.);
            s.material.specular_material = Vec3(0., 1., 1.);
            s.material.shininess = 16;
        }


        { //GLASS Sphere
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(1.0, -1.25, 0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Glass;
            s.material.ambient_material = Vec3(1., 0., 0.);
            s.material.diffuse_material = Vec3(1., 0., 0.);
            s.material.specular_material = Vec3(1., 0., 0.);
            s.material.shininess = 16;
            s.material.transparency = 1.0;
            s.material.index_medium = 1.5;
        }


        { //MIRRORED Sphere
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(-1.0, -1.25, -0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.ambient_material = Vec3(0., 1., 0.);
            s.material.diffuse_material = Vec3(0., 1., 0.);
            s.material.specular_material = Vec3(0., 1., 0.);
            s.material.shininess = 16;
            s.material.transparency = 0.;
            s.material.index_medium = 0.;
        }

        // { // Mesh
        //     meshes.resize(meshes.size() + 1);
        //     Mesh & mesh = meshes[meshes.size() - 1];
        //     mesh.loadOFF("data/meshes/sphere.off");
        //     mesh.centerAndScaleToUnit();
        //     mesh.scale(Vec3(0.5, 0.5, 0.5));
        //     mesh.translate(Vec3(1., -1.4, -0.3));
        //     mesh.build_arrays();
        //     mesh.material.ambient_material = Vec3(0., 0., 1.);
        //     mesh.material.diffuse_material = Vec3(0., 0., 1.);
        //     mesh.material.specular_material = Vec3(0., 0., 1.);
        //     mesh.material.shininess = 16;
        // }

    }

};



#endif