static void mazeChecks(){
    Maze maze;
    for(int test=0;test<1000;test++){
        maze.build(keys);
        std::queue<int> todo;bool seen[Maze::n]={true};
        todo.push(0);int visited=0,edges=0;
        while(!todo.empty()){
            int u=todo.front();todo.pop();++visited;
            const int near[]={u-6,u+1,u+6,u-1};
            for(int i=0;i<4;i++)if(!(maze.walls[u]&(1<<i))){
                int v=near[i];assert(v>=0&&v<60);
                assert((i!=1||u%6!=5)&&(i!=3||u%6!=0));
                assert(!(maze.walls[v]&(1<<((i+2)%4))));++edges;
                if(!seen[v]){seen[v]=true;todo.push(v);}
            }
        }
        assert(visited==60&&edges==118);
        for(int j:maze.jewels)assert(j>0&&j<59&&seen[j]);
    }
    puts("PASS - all cells and gems reachable in 1000 mazes");
}
static void tableChecks(){
    // Serve a range of plunger strengths, drive a simple flipper controller and track every ball.
    for(int id=0;id<5;++id){
        int hits=0,games=0,drains=0,played=0,score=0,bumps=0;
        for(int run=0;run<24;++run){
            game.start(id);auto& p=game.pin;int next=0;
            for(int j=0;j<120*50&&game.page==Play;++j){
                Input in;
                if(p.serve){
                    if(!p.wait&&p.charge<run*3+1)in.held=Fire;
                }else{
                    ++played;
                    for(auto& ball:p.balls)if(ball.alive){
                        assert(std::isfinite(ball.p.x+ball.p.y+ball.v.x+ball.v.y));
                        assert(ball.p.x>=0&&ball.p.x<W&&ball.p.y>0&&ball.p.y<H);
                        if(ball.p.y>166&&ball.p.y<197&&ball.v.y>28&&next<=j&&run%4){
                            in.held=ball.p.x<67?Left:Right;next=j+14;++hits;
                        }
                    }
                    if(next-j>5)in.held=Fire;
                }
                int lives=p.lives,prev=game.s.score;
                game.tick(in);
                if(game.s.score>prev)++bumps;
                drains+=lives-p.lives;
            }
            score+=game.s.score;games+=game.page==End;
        }
        printf("%s: %d points, %d contacts, %d flips, %d drains, %d finished, %d active steps\n",
               names[id],score,bumps,hits,drains,games,played);
        assert(played&&score&&hits&&drains);
    }
    for(int i=0;i<2;++i){
        game.start(0);auto& t=game.pin;t.serve=false;
        auto& b=t.balls[0];b.start({i?84.f:50.f,183},{0,130});
        for(int j=0;j<10;j++)game.tick({i?Right:Left});
        assert(b.v.y<-135);
    }
    game.start(0);auto& t=game.pin;t.serve=false;
    for(int j=0;j<3;j++){
        t.balls[0].start(t.peg(j)-V{0,14},{0,132});game.tick({});
    }
    assert(t.balls[1].alive&&t.boost);
    game.start(2);t.serve=false;
    for(int j=0;j<3;j++){
        t.balls[0].start(t.peg(j)-V{0,10},{0,100});game.tick({});
    }
    assert(t.open);t.balls[0].start(Tables::hub-V{0,15},{0,100});game.tick({});
    assert(!t.open&&t.level==2);
    game.start(3);t.serve=false;
    t.balls[0].start(t.portal(0),{0,33});game.tick({});
    assert(t.balls[0].gate>0&&(t.balls[0].p-t.portal(1)).len()<4);
    for(int j:{1,4}){
        game.start(j);t.serve=false;
        for(int i=0;i<t.total();i++){
            t.balls[0].start(t.tile(i)-V{0,j==1?7.f:8.f},{0,120});game.tick({});
        }
        assert(t.level==2);
    }
    puts("PASS - both flippers, multiball, reactor, teleport, block bank and drone wave");
}
static void toyChecks(){
    game.start(5);
    for(int i=0;i<35;i++){
        game.pop.row=i/5;game.pop.col=i%5;tap(Fire);
    }
    assert(!game.pop.left);waitSteps(90);
    assert(game.pop.left==35&&game.pop.level==2&&game.s.score>=490);
    game.start(6);tap(Left);tap(Right);
    float v=game.rotor.rate;assert(v>12);
    for(int i=0;i<52;i++)game.tick({Fire});
    assert(game.rotor.rate<1);
    tap(Voice);assert(game.s.mic);
    for(int i=0;i<60;i++){Input wind;wind.wind=1;game.tick(wind);}
    assert(game.rotor.rate>30);
    tap(Exit);assert(!game.s.mic);
    game.start(7);
    for(int& i:game.maze.jewels){game.maze.p=Maze::at(i);game.tick({});}
    game.maze.p=Maze::at(59);game.tick({});assert(game.maze.win>0);
    waitSteps(121);assert(game.maze.level==2&&game.maze.found==0);
    game.start(8);auto& a=game.sand;
    waitSteps(240);assert(a.count==0);
    tap(Fire);
    for(int i=0;i<15*120&&a.level==1&&!a.win;++i){
        game.tick({});
        int total=a.count;
        for(auto& row:a.sand)for(uint8_t z:row)total+=(z>0&&z<Glass::solid);
        assert(total==585);
    }
    printf("Hourglass: %d collected before refill\n",a.count);
    assert(a.win&&a.count>=a.target);
    waitSteps(93);assert(a.level==2&&a.closed);
    game.start(9);
    for(int i=0;i<6;i++){
        for(int j=0;j<1500&&game.echo.phase!=3;++j)game.tick({});
        assert(game.echo.phase==3&&game.echo.size==i+1);
        for(int j=0;j<=i;j++)tap(Key1<<game.echo.sequence[j]);
        assert(game.echo.phase==4);
    }
    for(int k=0;k<3;k++){
        waitSteps(900);assert(game.echo.phase==3);
        tap(Key1<<((game.echo.sequence[0]+1)%4));
    }
    waitSteps(98);assert(game.page==End);
    puts("PASS - bubble refill, spin brake and mic simulation, maze goal, sand conservation, echo wins and losses");
}
static void checks(){
    mazeChecks();tableChecks();toyChecks();
    game.home();game.settings.last=0;game.boot(740);
    for(int i=0;i<10;i++){
        tap(Key1<<i);assert(game.id==i&&game.page==Play);
        tap(Pause);uint32_t t=game.s.ticks;
        waitSteps(30);assert(game.s.ticks==t);
        tap(Pause);tap(Reset);assert(game.page==Play);
        tap(Exit);assert(game.page==Menu);
    }
    constexpr uint32_t controls[]={0,Left,Right,Up,Down,Fire,Fire|Left,Fire|Right,AcceptKey};
    for(int i=0;i<10;++i){
        game.start(i);uint32_t prev=0;
        for(int j=0;j<12000;++j){
            if(game.page==End)game.start(i);
            uint32_t k=(j%12)==0?controls[keys.pick(9)]:prev;
            Input in{k,k&~prev,keys.noise(),keys.noise(),keys.noise()*300,0,keys.pick(400)==1};
            game.tick(in);prev=k;
            if((j%79)==0)game.render(screen,in);
            assert(game.s.score>=0);
            if(i==7)assert(game.maze.p.x>=10&&game.maze.p.x<=125&&game.maze.p.y>=26&&game.maze.p.y<=217);
        }
        tap(Exit);
    }
    puts("PASS - shortcuts, pause, restart, return, 120000 mixed-input simulation steps");
}
