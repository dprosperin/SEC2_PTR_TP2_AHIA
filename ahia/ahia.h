#include "opencv2/opencv.hpp"
// #include "opencv2/imgproc/types_c.h" // uncomment this line with the new VM
// Change your make file with: g++ testCam.cpp -o perf -I /usr/local/include -I /usr/include/opencv4 -L /usr/local/lib -lopencv_core -lopencv_highgui -lopencv_imgproc -lopencv_videoio -lopencv_aruco -ldl
#include <opencv2/aruco.hpp>
#include <iostream>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>

using namespace std;
using namespace cv;
using namespace cv::aruco;

#define BILLION  1000000000L
#define MS  1000L

#define SCALE 2.0

struct stats{
  int nbSamples = 0;
  double mean = 0;
  double max = 0;
  double min = UINT_MAX;
};

/** \brief Mesure l'instant courrant
 *  \param point date de la mesure 
 * */
inline void measureTime(struct timespec *point);

/** \brief calcul la différence entre deux date en ms
 * 
 * */
double computeDiff(struct timespec *start, struct timespec *stop);

/** \brief Met à jour les valeurs min, max et moyenne
 *  \param s structure à mettre à jour
 * \param newValue nouvelle valeur à prendre en considération
 * */
void updateStats(struct stats *s, double newValue);

/** \brief Affichage des champs de la structure stats
 * \param s structure à afficher
 * */
void printStats(struct stats &s);

/** \brief Vérifie que les quatres marqueurs ont été trouvés.
 * \param    markerIds     vecteur contenant la liste des identifiants des marqueurs identifiés
 * \return   true si tous les marqueurs sont présents et false sinon
*/
bool checkMarkers(vector<int> &markerIds);

/** \brief Calcul la matrice de transformation
 * \param  markerCorners liste des positions des marqueurs
 * \param markerIds liste des identifiants des marqueurs
 * \param lambda matrice résultante
 * \param warped_image_size taille de l'image résultante
*/
void computeTransform(vector<vector<Point2f>> &markerCorners,
  vector<int> &markerIds, 
  Mat *lambda,
  Size *warped_image_size);

/** \brief Retourne le centre du disque s'il est sur l'image
 *  \param transformedImg image transformé
 *  \return Centre du disque s'il existe ou (-1,-1)
 * */
Point findDiskCenter(Mat &transformedImg);