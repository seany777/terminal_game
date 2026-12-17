#include<iostream>
#include<windows.h>
#include<cwchar>
#include<cmath>
#include<conio.h>
#include<string>
#include<fstream>
#include<sstream>
#include<vector>
#include<deque>
#include<time.h>
#define speed 0.1


using namespace std;
HANDLE console;
CONSOLE_FONT_INFOEX font{};
CONSOLE_SCREEN_BUFFER_INFOEX screen{};
//print element
SMALL_RECT area{
    0,0,299,99
};
COORD buf_size{300,100};
COORD start{0,0};


typedef struct elementinfo{
    int x,y;
    int type;
    string state="undefined";
}elementinfo;


CHAR_INFO buffer[100][300]{};
float buffer_dis[300];
DWORD written;//trash


vector<elementinfo> elements;
float player_x,player_y;
float sight=0;//0~360,11.25 도 씩 증가
BOOL ifw=false,ifa=false,ifd=false,ifs=false,ifleft=false,ifright=false,ifup=false,ifturn=false;

typedef struct dvector{
    float x,y;
    bool axis=true;
    dvector(float _x, float _y):x(_x),y(_y){}
    dvector(float _x, float _y,bool _axis):x(_x),y(_y),axis(_axis){}
    dvector(){x=0;y=0;}
}dvector;
deque<dvector> x_ax_vec;
deque<dvector> y_ax_vec;
vector<dvector> ax_vec;

float get_dist(dvector tar, dvector cur,int mod=1){
    if(mod==1){
        return sqrt((tar.x-cur.x)*(tar.x-cur.x)+(tar.y-cur.y)*(tar.y-cur.y));
    }else{
        return (tar.x-cur.x)*(tar.x-cur.x)+(tar.y-cur.y)*(tar.y-cur.y);
    }
}

int setTerminal();
void setPalette();
int mainmenu();
int mainplay(string room,int num);
void gotoxy(SHORT x,SHORT y){
    BOOL yar=SetConsoleCursorPosition(console, COORD{x, y});
    return;
}
void printlog(string title,string message){
    MessageBoxA(
    GetConsoleWindow(),
    message.c_str(),  // \n으로 줄바꿈
    title.c_str(),
    MB_OK | MB_ICONINFORMATION
);
}
int iftri(float px,float py,float x1,float y1,float x2,float y2,float x3,float y3){
    float a = (x1 - px) * (y2 - y1) - (x2 - x1) * (y1 - py);
    float b = (x2 - px) * (y3 - y2) - (x3 - x2) * (y2 - px);
    float c = (x3 - px) * (y1 - y3) - (x1 - x3) * (y3 - px);
    return (a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0);
}//code from https://hi-develop.tistory.com/20
int main(){
    //preprocess
    console=GetStdHandle(STD_OUTPUT_HANDLE);
    if( console==INVALID_HANDLE_VALUE || console==nullptr){
        cout<<"[log].console handle failure";
        return 1;
    }

    //menu
    mainmenu();
    //preprocess2
    setTerminal();
    setPalette();
    //game
    mainplay("start",0);
    
}
int mainplay(string room,int num){

    //background process+ 기본 유니코드 넣기;
    /*
    for(int i=0;i<100;i++){
        for(int j=0;j<300;j++){
            buffer[i][j].Char.UnicodeChar=L'\u2588';
            buffer[i][j].Attributes=12;
        }
    }
    for(int i=0;i<300;i++){
        buffer_dis[i]=0;
    }
    WriteConsoleOutputW(console,&buffer[0][0],buf_size,start,&area);
    */
    
    //get elements
    string path=".\\map\\"+room+".txt";
    ifstream file(path);
    string roominfo[18];
    for(int i=1;i<=17;i++){
        getline(file,roominfo[i]);
    }
    string message;
    getline(file,message);
    if(message!="message undefined"){
        printlog("notification",message);
    }
    string n_string;
    getline(file,n_string);
    int element_n;
    element_n=stoi(n_string);
    for(int i=0;i<element_n;i++){   
        elements.push_back({0,0,0,"unheld"});
        string inputline;
        getline(file,inputline);
        istringstream elementline(inputline);
        elementline>>elements[element_n].x>>elements[element_n].y>>elements[element_n].type;
    }

    //set variables
    player_x=2;
    player_y=6;
    sight=0;
while(1){
    //event tick
    clock_t start_tick=clock();
    //remove input and prev screen
    ifw=false;
    ifa=false;
    ifd=false;
    ifs=false;
    ifleft=false;
    ifright=false;
    ifup=false;
    for(int i=0;i<300;i++){
        buffer_dis[i]=420.0f;
    }
    //get input
    if(GetAsyncKeyState('W') & 0x8000){
        ifw=true;
    }
    if(GetAsyncKeyState('A') & 0x8000){
        ifa=true;
    }
    if(GetAsyncKeyState('S') & 0x8000){
        ifs=true;
    }
    if(GetAsyncKeyState('D') & 0x8000){
        ifd=true;
    }
    if(GetAsyncKeyState(VK_UP) & 0x8000){
        ifup=true;
    }
    if(GetAsyncKeyState(VK_LEFT) & 0x8000){
        ifleft=true;
    }
    if(GetAsyncKeyState(VK_RIGHT) & 0x8000){
        ifright=true;
    }
    
    //apply movement
    if(ifleft && !ifturn){
        sight-=22.5;
        ifturn=true;
    }
    else if(ifright && !ifturn){
        sight+=22.5;
        ifturn=true;
    }else{
        ifturn=false;
    }
    sight=fmod(sight,360);
    if(sight<0){
        sight+=360;
    }
    
    float sightrad=sight*3.14159265f/180.0f;

    float sins=sin(sightrad)*speed;
    float coss=cos(sightrad)*speed;
    float tans=tan(sightrad)*speed;
    if(ifw){
        player_x+=coss;
        player_y+=sins;
        if(player_x>=1 && player_x<=17 && player_y>=1 && player_y<=11 && roominfo[int(player_x)][int(player_y)]=='1'){
            player_x-=coss;
            player_y-=sins;
        }
    }
    if(ifa){
        player_x+=sins;
        player_y-=coss;
        if(player_x>=1 && player_x<=17 && player_y>=1 && player_y<=11 && roominfo[int(player_x)][int(player_y)]=='1'){
            player_x-=sins;
            player_y+=coss;
        }
    }
    if(ifs){
        player_x-=coss;
        player_y-=sins;
        if(player_x>=1 && player_x<=17 && player_y>=1 && player_y<=11 && roominfo[int(player_x)][int(player_y)]=='1'){
            player_x+=coss;
            player_y+=sins;
        }
    }
    if(ifd){
        player_x-=sins;
        player_y+=coss;
        if(player_x>=1 && player_x<=17 && player_y>=1 && player_y<=11 && roominfo[int(player_x)][int(player_y)]=='1'){
            player_x+=sins;
            player_y-=coss;
        }
    }
    //i love math!
    //apply element info
for(int i=0;i<element_n;i++){
    if(elements[i].type==1){
        //to do
}else if(elements[i].type==2){
    if(elements[i].x==int(player_x) && elements[i].y==int(player_y)){
        elements[i].state="held";
        elements[i].x=-1;
        elements[i].y=-1;
    }
}
}
    //check flag
    if(int(player_x)==17 && int(player_y)==6 && 1==0){
        break;
    }


    //printf("%f, %f\n",player_x,player_y);
    //printf("%f",sight);
    //gotoxy(0,0);
    //render screen(hardest)
    //how to render
    //check memo
    //i love 3d yey
    
    //gijun line
    //float a,b,x;
    //y=ax+b
    //generate hamsu
    //y=a(x-px)+py   y=ax-apx+py
    //a=tan((sight+90)*3.14159265f/180.0f);     //sight=0?
    //b=-a*(player_x)+player_y;
    //0<=sight<360

    //lets use raycasting!
    //x_ax_vec, y_ax_vec
    //<dvector>
    //75 37,37,1
    //4칸에 1개
    clock_t cur_tick=clock();
    if(cur_tick-start_tick<=33){
        Sleep(33-cur_tick+start_tick);
    }
    //continue;
    dvector player_loc={player_x,player_y};
    int sightlimit=8;
    for(int i=-37;i<=37;i++){
        float tar_sight=sight+i;
        //build x_ax_vec
        if(tar_sight<0){
            tar_sight+=360.0f;
        }else if(tar_sight>360){
            tar_sight-=360.0f;
        }

        float xincway,yincway;//-1 or 1
        dvector raystart;
        bool ifset=false;
        if(tar_sight>0 && tar_sight<90){
            xincway=1;
            yincway=1;
            raystart.x=floor(player_x)+1;
            raystart.y=floor(player_y)+1;
        }else if(tar_sight>90 && tar_sight<180){
            xincway=-1;
            yincway=1;
            raystart.y=floor(player_y)+1;
            raystart.x=floor(player_x);
        }else if(tar_sight>180 && tar_sight<270){
            xincway=-1;
            yincway=-1;
            raystart.y=floor(player_y);
            raystart.x=floor(player_x);
        }else if(tar_sight>270 && tar_sight<360){
            xincway=1;
            yincway=-1;
            raystart.y=floor(player_y);
            raystart.x=floor(player_x)+1;
        }else if(tar_sight==0 || tar_sight==360){
            xincway=1;
            yincway=0;
            ifset=true;
            raystart.y=player_y;
            raystart.x=floor(player_x)+1;
            for(int j=0;j<=sightlimit;j++){
                ax_vec.push_back(dvector{raystart.x+j,raystart.y,true});
            }
        }else if(tar_sight==90){
            xincway=0;
            yincway=1;
            ifset=true;
            raystart.x=player_x;
            raystart.y=floor(player_y)+1;
            for(int j=0;j<=sightlimit;j++){
                ax_vec.push_back(dvector{raystart.x,raystart.y+j,false});
            }
        }else if(tar_sight==180){
            xincway=-1;
            yincway=0;
            ifset=true;
            raystart.y=player_y;
            raystart.x=floor(player_x);
            for(int j=0;j<=sightlimit;j++){
                ax_vec.push_back(dvector{raystart.x-j,raystart.y,true});
            }
        }else if(tar_sight==270){
            xincway=0;
            yincway=-1;
            ifset=true;
            raystart.x=player_x;
            raystart.y=floor(player_y);
            for(int j=0;j<=sightlimit;j++){
                ax_vec.push_back(dvector{raystart.x,raystart.y-j,false});
            }
        }


        if(!ifset){
            float a,b,x;
            //y=ax+b
            //generate hamsu
            //y=a(x-px)+py   y=ax-apx+py
            //x-b=ay
            a=tan((tar_sight)*3.14159265f/180.0f);     //sight=0?
            b=-a*(player_x)+player_y;
            //x_ax_vec,y_ax_vec
            for(int j=0;j<=sightlimit;j++){
                x_ax_vec.push_back(dvector{raystart.x+j*xincway,a*(raystart.x+j*xincway)+b,true});
                y_ax_vec.push_back(dvector{(raystart.y+j*yincway-b)/a,raystart.y+j*yincway,false});
            }
            while(!x_ax_vec.empty() || !y_ax_vec.empty()){
                if(x_ax_vec.empty()){
                    ax_vec.insert(ax_vec.end(),x_ax_vec.begin(),x_ax_vec.end());
                    break;
                }else if(y_ax_vec.empty()){
                    ax_vec.insert(ax_vec.end(),y_ax_vec.begin(),y_ax_vec.end());
                    break;
                }
                float whichqueue=get_dist(x_ax_vec.front(),player_loc,0)-get_dist(y_ax_vec.front(),player_loc,0);
                if(whichqueue<0){
                    ax_vec.push_back(x_ax_vec.front());
                    x_ax_vec.pop_front();
                }else if(whichqueue>0){
                    ax_vec.push_back(y_ax_vec.front());
                    y_ax_vec.pop_front();
                }else if(whichqueue==0){
                    ax_vec.push_back(x_ax_vec.front());
                    x_ax_vec.pop_front();
                    y_ax_vec.pop_front();
                }else{
                    system("cls");
                    printf("Nan error occured. please move a little bit.");
                    break;
                }
            }
            
        }
        for(int j=0;j<size(ax_vec);j++){
            dvector cur_chk=ax_vec[j];
            int check_x=floor(cur_chk.x),check_y=floor(cur_chk.y);
            if(cur_chk.axis && xincway<0){
                check_x--;
            }
            if(!cur_chk.axis && yincway<0){
                check_y--;
            }
            if(check_x<1 || check_x>17 || check_y<1 || check_y>11){
                break;
            }
            if(roominfo[check_x][check_y]=='1'){
                float buf_dis=get_dist(player_loc,cur_chk)*cos(i*3.14159265f/180.0f);
                buffer_dis[4*(i+37)+3]=buf_dis;
                buffer_dis[4*(i+37)+2]=buf_dis;
                buffer_dis[4*(i+37)+1]=buf_dis;
                buffer_dis[4*(i+37)]=buf_dis;
                //i -37~37
                //-37  -> 0,1      2*(i+37)+1
                break;
            }
        }
        ax_vec.clear();
        x_ax_vec.clear();
        y_ax_vec.clear();
    }
    //flatten
    //buffer[100][300]
    //attribute: 0~12
    for(int i=0;i<300;i++){
        for(int j=50-min(48-int(buffer_dis[i]),48);j<=50+min(48-int(buffer_dis[i]),48);j++){
            buffer[j][i].Char.UnicodeChar=L'\u2588';
            buffer[j][i].Attributes=12-min(int(buffer_dis[i]),144);
        }
    }




    //add overlay
    //1~17/1~11->34,22
    for(int i=1;i<=17;i++){
        for(int j=1;j<=11;j++){
            if(roominfo[i][j]=='1'){
                buffer[70+2*(j-1)][250+2*(i-1)].Char.UnicodeChar=L'\u2588';
                buffer[70+2*(j-1)][250+2*(i-1)].Attributes=0;
                buffer[70+2*(j-1)+1][250+2*(i-1)].Char.UnicodeChar=L'\u2588';
                buffer[70+2*(j-1)+1][250+2*(i-1)].Attributes=0;
                buffer[70+2*(j-1)][250+2*(i-1)+1].Char.UnicodeChar=L'\u2588';
                buffer[70+2*(j-1)][250+2*(i-1)+1].Attributes=0;
                buffer[70+2*(j-1)+1][250+2*(i-1)+1].Char.UnicodeChar=L'\u2588';
                buffer[70+2*(j-1)+1][250+2*(i-1)+1].Attributes=0;
            }else{
                buffer[70+2*(j-1)][250+2*(i-1)].Char.UnicodeChar=L'\u2588';
                buffer[70+2*(j-1)][250+2*(i-1)].Attributes=12;
                buffer[70+2*(j-1)+1][250+2*(i-1)].Char.UnicodeChar=L'\u2588';
                buffer[70+2*(j-1)+1][250+2*(i-1)].Attributes=12;
                buffer[70+2*(j-1)][250+2*(i-1)+1].Char.UnicodeChar=L'\u2588';
                buffer[70+2*(j-1)][250+2*(i-1)+1].Attributes=12;
                buffer[70+2*(j-1)+1][250+2*(i-1)+1].Char.UnicodeChar=L'\u2588';
                buffer[70+2*(j-1)+1][250+2*(i-1)+1].Attributes=12;
            }
        }
    }
    //17,6
    buffer[80][282].Char.UnicodeChar=L'\u2588';
    buffer[80][282].Attributes=14;
    buffer[80][283].Char.UnicodeChar=L'\u2588';
    buffer[80][283].Attributes=14;
    buffer[81][282].Char.UnicodeChar=L'\u2588';
    buffer[81][282].Attributes=14;
    buffer[81][283].Char.UnicodeChar=L'\u2588';
    buffer[81][283].Attributes=14;
    //
    buffer[70+2*(int(player_y)-1)][250+2*(int(player_x-1))].Char.UnicodeChar=L'\u2588';
    buffer[70+2*(int(player_y)-1)][250+2*(int(player_x-1))].Attributes=15;
    buffer[70+2*(int(player_y)-1)+1][250+2*(int(player_x-1))].Char.UnicodeChar=L'\u2588';
    buffer[70+2*(int(player_y)-1)+1][250+2*(int(player_x-1))].Attributes=15;
    buffer[70+2*(int(player_y)-1)][250+2*(int(player_x-1))+1].Char.UnicodeChar=L'\u2588';
    buffer[70+2*(int(player_y)-1)][250+2*(int(player_x-1))+1].Attributes=15;
    buffer[70+2*(int(player_y)-1)+1][250+2*(int(player_x-1))+1].Char.UnicodeChar=L'\u2588';
    buffer[70+2*(int(player_y)-1)+1][250+2*(int(player_x-1))+1].Attributes=15;


    //print screen
    //system("cls");
    WriteConsoleOutputW(console,&buffer[0][0],buf_size,start,&area);
    //printf("%f, %f/ %f",player_x,player_y,sight);
    //clear
    memset(buffer,0,sizeof(buffer));
}    
//end of event tick
    return 0;
}
int setTerminal(){
    system("cls");
    font.cbSize=sizeof(font);
    GetCurrentConsoleFontEx(console,FALSE,&font);

    font.dwFontSize.X=3;
    font.dwFontSize.Y=2;
    wcscpy(font.FaceName,L"Consolas");
    SetCurrentConsoleFontEx(console,FALSE,&font);
    
    COORD fullscreenSize{};
    SetConsoleDisplayMode(
    console,
    CONSOLE_FULLSCREEN_MODE,
    &fullscreenSize
    );

    COORD terminalsize{
        600,200
    };
    SMALL_RECT tWindow{0,0,0,0};
    SetConsoleWindowInfo(console, TRUE, &tWindow);
    SetConsoleScreenBufferSize(console,terminalsize);
    SetConsoleWindowInfo(console, TRUE, &area);
    return 0;   
}
void setPalette(){
    screen.cbSize=sizeof(screen);
    GetConsoleScreenBufferInfoEx(console,&screen);
    for(int i=0;i<13;i++){
        BYTE brightness=static_cast<BYTE>(i*255/13);
        screen.ColorTable[i]=RGB(brightness,brightness,brightness);
    }//12색
    screen.ColorTable[13]=RGB(255,0,0);//red.for enemy
    screen.ColorTable[14]=RGB(255,230,0);//yellow.for exit or key
    screen.ColorTable[15]=RGB(150,135,0);//dark yellow.for not-onsight key
    screen.srWindow.Right++;
    screen.srWindow.Bottom++;
    SetConsoleScreenBufferInfoEx(console,&screen);
    
}
int mainmenu(){
    cout.flush();
    system("cls");
    int cur=1;
    int input;
    cout<<"   terminal game 3d"<<"\n"
        <<"   play"<<"\n"
        <<"   settings"<<"\n"
        <<"   exit"<<"\n\n\n"
        <<"key: up down space";
    gotoxy(2,cur);
    cout<<">";
    while(1){
        input=1;
        input=_getch();
        if(input==0 || input==224){
            gotoxy(2,cur);
            cout<<" ";
            input=_getch();
            if(input==72){
                cur--;
                if(cur==0)cur=3;
            }
            if(input==80){
                cur++;
                if(cur==4)cur=1;
            }
            gotoxy(2,cur);
            cout<<">";
        }else if(input==32){
            if(cur==1){
                system("cls");
                cout<<"make screen 3:2\n";
                cout<<"using ctrl+scroll down\n";
                cout<<"press any key\n";
                input=_getch();
                return 0;
            }
            else if(cur==2)break;
            else{
                system("cls");
                exit(0);
            }
        }
    }
    //settings
    while(1){
        cout.flush();
        system("cls");
        cout<<"\n";
        cout<<"SETTINGS"<<"\n"
            <<"   exit"<<"\n";
        input=_getch();
        if(input==32){
            mainmenu();
            return 0;
        }
    }
}
//the end