#if !defined _AHIA_H
#define _AHIA_H

#include "ahia.h"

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

#endif