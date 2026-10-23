
#include <stdlib.h>

#include "asservissement.h"
#include "UART_Protocol.h"
#include "Robot.h"
#include "ToolBox.h"
#include "QEI.h"
#include "Utilities.h"
#include "math.h"
#include "Ghost.h"
#include "timer.h"

volatile Ghost Rotation;
Point P;
Point A;
Point B;
extern int etapeghost;
volatile int attente;


volatile float VitesseTheta=0;
volatile float VitesseLineaire = 0;

float AccelerationTheta= 2;
float VitesseThetaMax= 5;

extern  unsigned long timestamp;
float AccelerationLineaire= 0.5;
float VitesseLinMax= 2;
volatile int compteur_etape;
 volatile int etapecarre=75;
Ghost longitunal;

void RotationGhost() {
 
    
Rotation.ThetaRestant= ModuloByAngle(Rotation.ThetaGhost,Rotation.ThetaWay)-Rotation.ThetaGhost;//]-pi, pi] 90 
            
    Rotation.ThetaArret = VitesseTheta*VitesseTheta /(2*AccelerationTheta);
            
    Rotation.incrementTheta =VitesseTheta/FREQ_ECH_QEI ;
    
        if(VitesseTheta<0){
        Rotation.ThetaArret=-Rotation.ThetaArret;
    }
    
    if(((Rotation.ThetaArret >= 0 && Rotation.ThetaRestant>=0) || (Rotation.ThetaArret <= 0 && Rotation.ThetaRestant <=0)) && (fabs(Rotation.ThetaRestant) >= fabs(Rotation.ThetaArret)))
    {
        if (Rotation.ThetaRestant > 0) {
            VitesseTheta = Min(VitesseTheta + AccelerationTheta/ FREQ_ECH_QEI,VitesseThetaMax);
        }
        else if (Rotation.ThetaRestant < 0) {
            VitesseTheta = Max(VitesseTheta - AccelerationTheta/ FREQ_ECH_QEI,-VitesseThetaMax);// 
        }        
    }
    else {
        
        if (VitesseTheta >0) {
            
           VitesseTheta = Max(VitesseTheta - AccelerationTheta/ FREQ_ECH_QEI,0.0);
        }
        
        else if (VitesseTheta <0) {
           VitesseTheta = Min(VitesseTheta + AccelerationTheta/ FREQ_ECH_QEI,0.0);
        }
        if (fabs(Rotation.ThetaRestant) < Abs(Rotation.incrementTheta)){
            Rotation.incrementTheta = Rotation.ThetaRestant;
        }
    }
 
   Rotation.ThetaGhost = Rotation.ThetaGhost + Rotation.incrementTheta;
   
   if(VitesseTheta==0 && fabs(Rotation.ThetaRestant) <0.01){
       Rotation.ThetaGhost = Rotation.ThetaWay;
       Rotation.X_Ghost=Rotation.X;
       Rotation.Y_Ghost=Rotation.Y;
       etapeghost=TRANSLATION;
        
   }

}



void Longueur() {

   
    longitunal.longRestant =  longitunal.HypoWay-longitunal.ThetaGhost;
    
    longitunal.ThetaArret = VitesseLineaire*VitesseLineaire /(2*AccelerationLineaire);
            
    longitunal.incrementTheta =VitesseLineaire/FREQ_ECH_QEI ;
    
        if(VitesseLineaire<0){
        longitunal.ThetaArret=-longitunal.ThetaArret;
    }
    
    if(((longitunal.ThetaArret >= 0 && longitunal.longRestant>=0) || (longitunal.ThetaArret <= 0 && longitunal.longRestant <=0)) && (Abs(longitunal.longRestant) >= Abs(longitunal.ThetaArret)))
    {
        if (longitunal.longRestant > 0) {
            VitesseLineaire = Min(VitesseLineaire + AccelerationLineaire/ FREQ_ECH_QEI,VitesseLinMax);
        }
        else if (longitunal.longRestant < 0) {
            VitesseLineaire = Max(VitesseLineaire - AccelerationLineaire/ FREQ_ECH_QEI,-VitesseLinMax);// 
        }        
    }
    
    else {
        
        if (VitesseLineaire >0) {
            
           VitesseLineaire = Max(VitesseLineaire - AccelerationLineaire/ FREQ_ECH_QEI,0);
        }
        
        else if (VitesseLineaire <0) {
           VitesseLineaire = Min(VitesseLineaire + AccelerationLineaire/ FREQ_ECH_QEI,0);
        }
        if (Abs(longitunal.longRestant) < Abs(longitunal.incrementTheta)){
            longitunal.incrementTheta = longitunal.longRestant;
        }
    }
   
    longitunal.ThetaGhost = longitunal.ThetaGhost + longitunal.incrementTheta;
//       longitunal.X_Ghost =   longitunal.X_Ghost_depart + longitunal.ThetaGhost * cos(M_PI);
//       longitunal.Y_Ghost = longitunal.Y_Ghost_depart + longitunal.ThetaGhost * sin(M_PI);
        longitunal.X_Ghost =   longitunal.X_Ghost_depart + longitunal.ThetaGhost * cos(Rotation.ThetaGhost);
        longitunal.Y_Ghost = longitunal.Y_Ghost_depart + longitunal.ThetaGhost * sin(Rotation.ThetaGhost);
   
   
//   UartEncodeAndSendMessage(0x81,72,payload);
    Send_GhostLong();
  
    
    
    
 if (Abs(longitunal.HypoWay - longitunal.ThetaGhost) < 0.01 && Abs(VitesseLineaire) < 0.01) {
    VitesseLineaire = 0;
    longitunal.ThetaGhost = 0;

    longitunal.X_Ghost_depart += longitunal.HypoWay * cos(Rotation.ThetaGhost);
    longitunal.Y_Ghost_depart += longitunal.HypoWay * sin(Rotation.ThetaGhost);
    longitunal.X_Ghost = longitunal.X_Ghost_depart;
    longitunal.Y_Ghost = longitunal.Y_Ghost_depart;
    attente =1;
   
    

    etapeghost = ATTENTE;
}

}

void EtatGhost(){
    
    
    switch(etapeghost){
        
        case ATTENTE: 
             longitunal.ThetaGhost =0;
             break;
        case ROTATION  :
           RotationGhost();
          
            break; 
        
        case TRANSLATION :
            Longueur();
        
            break; 
        
      
    }
    
}
void Waypoint(){
    float x,y;
    x= longitunal.X_Ghost_depart +longitunal.HypoWay*cos(Rotation.Waysave);
    y= longitunal.Y_Ghost_depart +longitunal.HypoWay*sin(Rotation.Waysave);
    
    unsigned char payload [8];
    getBytesFromFloat(payload,0,x);
    getBytesFromFloat(payload,4,y);
    UartEncodeAndSendMessage(0x83,8,payload);
}

void Send_Ghost(){
    
   unsigned char payload[24];
   getBytesFromFloat(payload,0,robotState.PDLin.erreur);
   getBytesFromFloat(payload,4,Rotation.Y_Ghost);
   getBytesFromFloat(payload, 8,Rotation.ThetaGhost *180/M_PI);
   getBytesFromFloat(payload,12,Rotation.HypoWay);
   getBytesFromFloat(payload,16, longitunal.ThetaGhost);
   getBytesFromFloat(payload, 20,Rotation.ThetaGhost);
   
  
   
   UartEncodeAndSendMessage(0x84,24,payload);
    
}
void Send_GhostLong(){

     unsigned char payload[20];
     getBytesFromFloat(payload,0,longitunal.X_Ghost);
     getBytesFromFloat(payload,4,longitunal.Y_Ghost);
     getBytesFromFloat(payload,8, longitunal.ThetaGhost);
     getBytesFromFloat(payload,12,B.x);
     getBytesFromFloat(payload,16,B.y);
     
     
     UartEncodeAndSendMessage(0x82,20,payload);
}

void carre(){
    
    
    switch(etapecarre){
        
        case ATTENTE: 
             if(timestamp>=500){
             timestamp = 0;
             longitunal.ThetaGhost =0;
             etapecarre=DROIT;
             }
             break;
             
        case ATTENTE2:
            if(attente==1 && timestamp>=500){
                attente=0;
                etapecarre=2+compteur_etape;
                timestamp=0;
            }
                
             break;
             
             
        case  DROIT:
             
            Consigne(0.75-0.115,0,0);
            compteur_etape++;
            etapecarre=ATTENTE2;
           
            break; 
        
        case  POINTA:
           Consigne(0.75-0.115,1.25-0.115,0);
            compteur_etape++;
            etapecarre=ATTENTE2;
            break; 
        case POINTB:
            Consigne(0.75-0.115,1.75-0.115,0);
             compteur_etape++;
            etapecarre=ATTENTE2;
            break;
        case POINTC:
            Consigne(1.25-0.115,1.75-0.115,0);
             compteur_etape++;
            etapecarre=ATTENTE2;
            break;
        case POINTD:
            Consigne(1.25-0.115,1.25-0.115,0);
             compteur_etape++;
            etapecarre=ATTENTE2;
            break;
        case POINTR:
            Consigne(0.75-0.115,1.25-0.115,0);
             compteur_etape++;
            etapecarre=ATTENTE2;
            break;
        case POINTE:
             //Consigne(0,0,0);
            
            Consigne(1-0.115,1.5-0.115,0);
            compteur_etape=0;
            etapecarre=75;
     
            break;
  
    }


}




//void Distance_to_waypoint(){
// 
//    //Rotation.DisPro= Rotation.HypoWay*cos(robotState.angleRadianFromOdometry-Rotation.ThetaWay);
//    //Rotation.DisPar = sqrt(robotState.xPosFromOdometry*robotState.xPosFromOdometry+robotState.yPosFromOdometry*robotState.yPosFromOdometry);
//    //Rotation.ecartangle = atan((Rotation.HypoWay*sin(Rotation.ThetaWay-robotState.angleRadianFromOdometry))/(Rotation.DisPro-Rotation.DisPar));
//    P.x=Rotation.X;
//    P.y=Rotation.Y;
//    
//    Rotation.DisPro = Projete(0,0,B.x,B.y);
//}
//

//
//
//double Projete( double xA, double yA,double bx, double by){
//double dx = bx - xA;;
//double dy = by - yA;
//    
//double t =
//    (( Rotation.X - xA) * dx + ( Rotation.Y - yA) * dy)
//    / (dx * dx + dy * dy);
//
//double xp = xA + t * dx;
//double yp = yA + t * dy;
//
//double distance =
//    sqrt(
//        (xp - xA) * (xp - xA) +
//        (yp - yA) * (yp - yA)
//    );
//
//return distance;
//}
