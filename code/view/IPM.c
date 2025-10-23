#include "IPM.h"

#define M_PI      3.14159265359
#define IMAGEH    /*图像高度*/   120
#define IMAGEW    /*图像宽度*/   188
#define DeltaX    /*过摄像头且平行于支撑杆的直线与旋转中心的距离（向前平移为正，单位：cm）*/  7
#define Height    /*摄像头高度（单位：cm）*/  55
#define CAM_Angle /*镜头光轴与竖杆夹角的角度（角度制）*/   56
#define Alpha     /*摄像头X方向最大张角的半角(角度制)*/ 51
//#define MOVE      /*Y方向平移量（缩放前）*/   -16
//#define times     /*缩放倍率*/    0.6
#define Ang2Rad 0.017453292519943295 //角度转弧度常量

double K_x_1, K_x_2, K_x_3, K_x_4, C_x_1, C_x_2;
double K_y_1, K_y_2, K_y_3, C_y_1, C_y_2;
double K_r, K_r_1, K_r_2, K_r_3, K_r_4, K_r_5, K_r_6, K_r_7, K_r_8;
double X_0, Y_0, Z_0;
double TAN_A, Beta = Ang2Rad*CAM_Angle;
double W = (double)IMAGEW, H = (double)IMAGEH;

void IPM_init(float ay, float ax){
    TAN_A = tan(Ang2Rad*Alpha);
    double h=(double)Height;
    double Delta = (double)DeltaX;
    double Theta = Ang2Rad*ay;
    double Phi   = Ang2Rad*ax;
    double Theta_Beta = Theta-Beta;
    K_x_1 = TAN_A*cos(Theta_Beta)/W;
    K_x_2 = TAN_A*sin(Theta_Beta)*sin(Phi)/W;
    K_x_3 = -TAN_A*sin(Theta_Beta)/W;
    K_x_4 = TAN_A*cos(Theta_Beta)*sin(Phi)/W;
    C_x_1 = -sin(Theta_Beta)*cos(Phi);
    C_x_2 = -cos(Theta_Beta)*cos(Phi);

    K_y_1 = TAN_A*cos(Phi)/W;
    K_y_2 = K_x_3;
    K_y_3 = K_x_4;
    C_y_1 = sin(Phi);
    C_y_2 = C_x_2;

    X_0 = Delta*cos(Theta)+h*sin(Theta)*cos(Phi);
    Y_0 = -h*sin(Phi);
    Z_0 = -Delta*sin(Theta)+h*cos(Theta)*cos(Phi);

    K_r = W/TAN_A;
    K_r_1 = -C_y_1;
    K_r_2 = cos(Phi);
    K_r_3 = -C_x_1;
    K_r_4 = sin(Theta_Beta)*sin(Phi);
    K_r_5 = -C_x_2;
    K_r_6 = cos(Theta_Beta);
    K_r_7 = cos(Theta_Beta)*sin(Phi);
    K_r_8 = -sin(Theta_Beta);
}

//Inverse Perspective Mapping
void IPM(sint16 x, sint16 y, float *result){
    float a = (H-2*y-0.5), b = (W-2*x-0.5);
    result[0] = 94.0f - (float)(Y_0-Z_0*(b*K_y_1+C_y_1)/(a*K_y_2+b*K_y_3+C_y_2)); //x'
    result[1] = 120.0f - (float)(X_0-Z_0*(a*K_x_1+b*K_x_2+C_x_1)/(a*K_x_3+b*K_x_4+C_x_2)); //y'
}
//void IPM(sint16 x, sint16 y, float *result){
//    double a = (double)(H-2*y-0.5), b = (double)(W-2*x-0.5);
//    result[0] = 94.0f - (float)(Y_0-Z_0*(b*K_y_1+C_y_1)/(a*K_y_2+b*K_y_3+C_y_2)); //x'
//    result[1] = 120.0f - (float)(X_0-Z_0*(a*K_x_1+b*K_x_2+C_x_1)/(a*K_x_3+b*K_x_4+C_x_2)); //y'
//}

bool Re_IPM(float x, float y, int *result){
    double X_1=(X_0-120.0+y), Y_1=(Y_0-94.0+x);
    result[0] = (int)round(0.5*(W+K_r*(X_1*K_r_1+Y_1*K_r_2)/(X_1*K_r_3+Y_1*K_r_4+Z_0*K_r_5))); //x'
    result[1] = (int)round(0.5*(H+K_r*(X_1*K_r_6+Y_1*K_r_7+Z_0*K_r_8)/(X_1*K_r_3+Y_1*K_r_4+Z_0*K_r_5))); //y'
    if(result[0]<0 || result[0]>=188 || result[1]<0 || result[1]>=120) return false;
    return true;
}
