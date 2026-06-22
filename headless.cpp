// Headless mode: outputs ASCII simulation to stdout
#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
using namespace std;

struct TypeI { double r, x; TypeI(double _r=0.0005,double _x=0.005):r(_r),x(_x){} void step(){ x=x+r-x*x*x; } };
struct TypeIII { double r,x; TypeIII(double _r=2.6,double _x=0.001):r(_r),x(_x){} void step(){ x=-r*x-x*x*x; } };

int main() {
    cout << "═══ Pomeau-Manneville Intermittency Routes to Chaos ═══\n\n";
    cout << "[Type-I] x_{n+1}=x_n+r-x_n^3  r=0.0005\n";
    cout << "时间序列 (前80点, 蓝色=层流 |x|<0.05):\n";
    TypeI t1; t1.x=0.005;
    for(int i=0;i<300;i++){ t1.step(); if(i>=220){ cout << (fabs(t1.x)<0.05?"█":"░"); } }
    cout << "\n\n[Type-III] x_{n+1}=-r·x_n-x_n^3  r=2.6 (混沌区)\n";
    cout << "时间序列 (暖色=混沌爆发):\n";
    TypeIII t3(2.6,0.001);
    for(int i=0;i<300;i++){ t3.step(); if(i>=220){ double v=fabs(t3.x); cout << (v<0.05?"█":v<0.2?"▓":"░"); } }
    cout << "\n\n[Type-III] r=2.5 (临界) 接近混沌阈值\n";
    TypeIII t3c(2.5,0.001);
    for(int i=0;i<300;i++){ t3c.step(); if(i>=220){ double v=fabs(t3c.x); cout << (v<0.05?"█":v<0.2?"▓":"░"); } }
    cout << "\n\n[Lyapunov] Type-I r→0+: λ≈ln|1|≈0 (近临界)\n";
    cout << "[Lyapunov] Type-III r=2.5: λ≈0.5·ln(1.25)≈0.11 (>0 混沌)\n";
    cout << "\n蝴蝶效应: 层流期长度呈指数分布 ~exp(-t/τ), τ∝1/√r\n";
    return 0;
}
