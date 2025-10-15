/**
 * 60fps3.mp4 247
 * 60fps5.mp4 273 645
 * 60fps6.mp4
 * 60fps7.mp4 214 537 762 1023 1301 1453
 * */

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

int main(int argc, char *argv[]){
  if (argc < 2){
    cout << "Filename not found" << endl;
    exit(EXIT_FAILURE);
  }
  string fileName = argv[1];
  vector<int> pauseTime;
  vector<int>::iterator itPauseTime = pauseTime.end();
  bool stepByStep = false;

  for (int i = 2; i < argc; i++){
    cout << argv[i] << endl;
    pauseTime.push_back(atoi(argv[i]));
    itPauseTime = pauseTime.begin();
  }

  int nb_frame = 1;
  // Définition des marqueurs à rechercher sur l'image et de leurs paramètres
  Ptr<cv::aruco::Dictionary> dictionary = aruco::getPredefinedDictionary(cv::aruco::DICT_4X4_250);
	Ptr<cv::aruco::DetectorParameters> parameters = cv::aruco::DetectorParameters::create();

  // Déclaration de vecteurs contenant la position des marqueurs et leur identifiant
  vector<vector<Point2f>> markerCorners, rejectedCandidates;
  vector<int> markerIds;

  // Déclaration d'une matrice pour stocker une image
  Mat inputImg, cpy_frame;

  // création d'une source video (ici un fichier, mettre 0 pour une webcam)
  VideoCapture cap(fileName); 

  // Affichage du nombre d'image par seconde de la vidéo
  double fps = cap.get(CAP_PROP_FPS);
  cout << "Frames per second using video.get(CAP_PROP_FPS) : " << fps << endl;
   
  // Vérification sur la source est bien ouverte
  if(!cap.isOpened()){
    cout << "Error opening video stream or file" << endl;
    return -1;
  }
  
  struct timespec start, stop; // structure pour représenter une date
  struct stats statsCapture, statsMarkers, statsComputeTransform,
   statsApplyTransform, statsFindCenter;

  Mat transform;   // Matrice de transformation
  Size image_size; // taille de l'image après transformation
  bool isTransformComputed = false;

  while(1){
    // Copie de l'image courante de la source    
    measureTime(&start);
    cap >> inputImg;
    measureTime(&stop);
    updateStats(&statsCapture, computeDiff(&start, &stop));

    // Test si s'il y a une image (on quitte la boucle s'il n'y a pas d'image)
    if (inputImg.empty()){
      break;
    }
    
    // Recherche des marqueurs dans l'image. Les positions des marqueurs trouvés
    // sont dans les structures markerCorners et leur identifiants dans markerIds
    measureTime(&start);
    detectMarkers(inputImg, dictionary, markerCorners, markerIds, parameters, rejectedCandidates);
    measureTime(&stop);
    updateStats(&statsMarkers, computeDiff(&start, &stop));
   
    // Recopie de l'image InputImg dans cpy_frame puis ajout des marqueurs sur l'image
    inputImg.copyTo(cpy_frame);
    if (markerIds.size()){
      cv::aruco::drawDetectedMarkers(cpy_frame, markerCorners, markerIds);
    }

    // Affichage de l'image d'entrée
    imshow("Image d'entrée avec les marqueurs",cpy_frame);
   
    if (checkMarkers(markerIds)){
      measureTime(&start);
      computeTransform (markerCorners, markerIds, &transform, &image_size);
      measureTime(&stop);
      updateStats(&statsComputeTransform, computeDiff( &start, &stop));
      isTransformComputed = true;
    }

    if (isTransformComputed){
      Mat transformedImg;
      // Application de la transformation à l'image d'entrée
      measureTime(&start);
      warpPerspective(inputImg, transformedImg, transform, image_size );
      measureTime(&stop);
      updateStats(&statsApplyTransform, computeDiff(&start, &stop));

      measureTime(&start);
      Point center = findDiskCenter(transformedImg);
      measureTime(&stop);
      updateStats(&statsFindCenter, computeDiff(&start, &stop));
      
      // Ajout d'un cercle sur l'image transformée  si le centre est détecté
      if (center.x != -1){       
        circle(transformedImg, center, 5, Scalar(0,255,0), -1);
      }

      imshow("Image après transformation",transformedImg);
    }

    // Press  ESC on keyboard to exit
    nb_frame ++;
    char c;
    system("clear");
    cout << "frame: " << nb_frame << endl;
    if (itPauseTime != pauseTime.end() && nb_frame == *itPauseTime){
      itPauseTime ++;
      stepByStep = true;
    }

    if (stepByStep){
      cout << "esc to exit, enter for next image, p to play" << endl;
      c=(char)waitKey(0);
    } else {
      cout << "esc to exit" << endl;
      c =(char)waitKey(1);
    }
    if(c==27){
      break;
    } else if (c == 112){
      stepByStep = false;
    }
  }
 
  // When everything done, release the video capture object
  cap.release();

  printStats(statsCapture);
  printStats(statsMarkers);
  printStats(statsComputeTransform);
  printStats(statsApplyTransform);
  printStats(statsFindCenter);

  // Closes all the frames
  destroyAllWindows();
	
  return 0;
}

inline void measureTime(struct timespec *point){
    if( clock_gettime( CLOCK_THREAD_CPUTIME_ID, point) == -1 ) {
      perror( "clock gettime" );
      exit( EXIT_FAILURE );
    }
}

double computeDiff(struct timespec *start, struct timespec *stop){
  double accum;
    accum = (double)( stop->tv_sec - start->tv_sec )
          + (double)( stop->tv_nsec - start->tv_nsec )
            / BILLION;
    accum *= MS;
    return accum;
}

void updateStats(struct stats *s, double newValue){
  s->nbSamples ++;
  if (newValue > s->max){
    s->max = newValue;
  }
  if (s->min > newValue){
    s->min = newValue;
  }
  s->mean = (s->mean*(s->nbSamples-1) + newValue)/s->nbSamples;
}

void printStats(struct stats &s){
  cout << "mean:" << s.mean << ", min:"
  << s.min << ", max: " << s.max 
  << " (samples:" << s.nbSamples << ")" << endl;
}

bool checkMarkers(vector<int> &markerIds){
  bool isMarkersDetected = false;
  char idsDetected = 0;
  if (markerIds.size() > 3){
    int idx = 0;
    for (auto& id : markerIds){
      if (id < 4){
        idsDetected |= (1 << id);
      }
    }
    isMarkersDetected = (idsDetected == 0xF);
  }
  return isMarkersDetected;
}


void computeTransform(vector<vector<Point2f>> &markerCorners,
  vector<int> &markerIds, 
  Mat *lambda,
  Size *warped_image_size){
  int cmpt = 0;
  Point2f inputQuad[4];
  Point2f outputQuad[4];

  // Ordonne les quatres marqueurs
  for (auto& id : markerIds)
  {
    if (id < 4){
      inputQuad[id] = markerCorners[cmpt][0];
    }
    cmpt ++;
  }

  // Calcul de la taille de l'image transformée
  outputQuad[0].x = 0;
  outputQuad[0].y = 0;
  outputQuad[1].x = (float)norm(inputQuad[1] - inputQuad[3])/SCALE;
  outputQuad[1].y = 0;
  outputQuad[2].x = outputQuad[1].x;
  outputQuad[2].y = (float)norm(inputQuad[0] - inputQuad[2])/SCALE;
  outputQuad[3].x = 0;
  outputQuad[3].y = outputQuad[2].y;

  *warped_image_size = Size(cvRound(outputQuad[2].x), cvRound(outputQuad[2].y));

  // Get the Perspective Transform Matrix i.e. lambda 
  *lambda = getPerspectiveTransform( inputQuad, outputQuad );
}

Point findDiskCenter(Mat &transformedImg){
  Point p(-1,-1);
  Mat dilateImg, thresImg, imgGrayscale;
  // Conversion en niveau de gris
  cvtColor(transformedImg, imgGrayscale, CV_BGR2GRAY);
  // Seuillage
  threshold(imgGrayscale, thresImg, 100, 255,0);

  // Dilatation pour supprimer les potentiels artefacts
  int erosion_size = 10;
  Mat element = getStructuringElement( MORPH_ELLIPSE,
                    Size( 2*erosion_size + 1, 2*erosion_size+1 ),
                    Point( erosion_size, erosion_size ) );      
  dilate(thresImg, dilateImg, element);

  // detect the contours on the binary image using cv2.CHAIN_APPROX_NONE
  vector<vector<Point>> contours;
  vector<Vec4i> hierarchy;
  findContours(dilateImg, contours, hierarchy, RETR_TREE, CHAIN_APPROX_NONE);
  
  // draw contours on the original image
  Mat image_copy = transformedImg.clone();

  if (contours.size() > 1){ // Par défaut l'image entière est le contour
    // Calcule le centre du contour
    Moments m = moments(contours[1], false );
    p.x = m.m10/m.m00;
    p.y = m.m01/m.m00;
  }
  return p;
}
