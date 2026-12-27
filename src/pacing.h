// One step after sustained misses. Don't react to a loading pause or one slow frame.
// Enter low resolution only in gameplay. Probe upwards slowly to avoid flicker.
typedef struct { int count,slow,stable,us,hold,night,pressure,miss,late_swap,recent_wait,burst; } Controller;
static Controller budget;
// User limit: 75% in each dimension. 12 * (64 x 48) = 768 x 576.
enum { MIN_SCALE = 12, MAX_SCALE = 16 };
static int legal_scale(int v){return v<MIN_SCALE?MIN_SCALE:v>MAX_SCALE?MAX_SCALE:v;}
static int adjust(Controller *state, int level, long long us, long long swap_us, int scene) {
    level=legal_scale(level);
    const int night=scene==1;
    if (us <= 0 || us >= 100000) {
        *state=(Controller){0};
        return level;
    }
    // A single streaming hitch must not lower resolution. A sustained
    // burst during a turn cannot wait for two 15-frame averages.
    state->burst=us>=42000 ? state->burst+1 : 0;
    if(state->burst>=3 && level>MIN_SCALE){
        int step=level>=MIN_SCALE+2?2:1;
        *state=(Controller){.night=night,.hold=9};
        return level-step;
    }
    // L3/L6 have brief runs of missed vblanks when a curve comes into view.
    // Pair only actual long presents across the 15-frame sample boundary.
    // A lone CPU stall or a slow swap that met the frame budget is insufficient.
    if(state->recent_wait>0)state->recent_wait--;
    if(!scene)state->recent_wait=0;
    if(scene && us>=42500 && swap_us>=18500){
        if(state->recent_wait && level>MIN_SCALE){
            int step=swap_us>=32000 && us>=48000 && level>=MIN_SCALE+2 ? 2 : 1;
            *state=(Controller){.night=night,.hold=8};
            return level-step;
        }
        state->recent_wait=18;
    }
    // Night harbour reflections can stall presentation at 768p even
    // with few geometry draws. Start at 624p until the scene settles.
    // The sky marker is per frame, so other levels keep their old policy.
    if(night){
        if(!state->night && level>13){
            *state=(Controller){.night=1,.hold=12};
            return 13;
        }
        state->night=1;
        state->pressure+=swap_us>11200;
        state->miss+=us>38200;
        // A 50 ms frame with most time in swap is different from an
        // isolated CPU hitch. Never drop below 576p even on a long stall.
        state->late_swap+=swap_us>=21000;
        if(level>MIN_SCALE && state->late_swap>=2 && state->miss>=1){
            *state=(Controller){.night=1,.hold=7};
            return level-1;
        }
        if((state->pressure>=4 || state->miss>=2) && level>MIN_SCALE){
            *state=(Controller){.night=1,.hold=12};
            return level-1;
        }
    }else if(state->night)*state=(Controller){0};
    state->us+=(int)(us>55000 ? 55000 : us);
    state->slow+=us>35500;
    if (++state->count<15) return level;
    if (state->hold>0) state->hold--;
    if (state->us>15*34200 && state->slow>=3) {
        if (level>MIN_SCALE) level-= (level>=MIN_SCALE+2 && state->us>15*37600) ? 2 : 1;
        state->stable=0;
        state->hold=10;
    } else if((night && (state->pressure || state->miss)) || state->recent_wait){
        state->stable=0;
    } else if (state->us<15*33550 && state->slow<=1 && !state->hold) {
        if (level<16 && ++state->stable>=9) {
            level++;
            state->stable=0;
        }
    } else state->stable=0;
    state->count=state->us=state->slow=state->pressure=state->miss=state->late_swap=0;
    return level;
}
// When the L7 camera returns to the open lawn, avoid spending another
// 20 seconds at reduced detail. Require 45 quiet frames. If the higher
// scale immediately causes pressure, wait 10s before another early probe.
typedef struct {int quiet,probe,cool;} Recovery;
static int recover_school(Recovery *r,int prev,int next,int school,int calls,long long us,long long swap){
    if(!school){ *r=(Recovery){0};return next; }
    if(next<prev && r->probe)r->cool=300;
    if(r->probe)r->probe--;
    if(r->cool)r->cool--;
    if(next!=prev || prev==MAX_SCALE || r->cool || calls<120 || calls>235 ||
       us<31000 || us>33900 || swap>4000){
        r->quiet=0;
        return next;
    }
    if(++r->quiet<45)return next;
    r->quiet=0;r->probe=40;
    return legal_scale(prev+2);
}
#ifndef TEST_ADJUST_ONLY
static long long deadline;
static void pace(int enabled, long long now){
    // Limit simulation cadence after submit. The GPU can work while the CPU sleeps.
    if(!enabled){ deadline=0; return; }
    if(deadline && now<deadline && deadline-now<=33333){
        struct timespec until={deadline/1000000,(deadline%1000000)*1000};
        while(clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&until,NULL)==EINTR){}
    }
    if(!deadline || now-deadline>2500 || deadline-now>33333) deadline=now;
    deadline+=33235;
}
#endif
