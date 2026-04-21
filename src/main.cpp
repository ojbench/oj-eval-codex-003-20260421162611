#include <bits/stdc++.h>
using namespace std;

struct Submission { int prob; string status; int time; };
struct ProblemState { bool solved=false; int first_ac_time=0; int wrong_before_ac=0; };
struct Team { string name; vector<ProblemState> probs; vector<Submission> submissions; };

struct RankingKey { int solved=0; long long penalty=0; vector<int> times_desc; };

struct SystemState {
    bool started=false; int duration=0; int m=0; bool frozen=false;
    unordered_map<string, Team> teams;
    vector<string> current_ranking; // last flushed order
};

struct TeamFreeze { vector<bool> pre_solved; vector<int> pre_wrong; vector<int> pre_first_ac_time; vector<int> freeze_submits; };
static unordered_map<string, TeamFreeze> perTeamFreeze;

static inline int pidx(char c){ return c-'A'; }

static RankingKey key_unfrozen(const Team &t, int m){ RankingKey k; k.times_desc.reserve(m); for(int i=0;i<m;++i){ const auto &ps=t.probs[i]; if(ps.solved){ ++k.solved; k.penalty += 1LL*20*ps.wrong_before_ac + ps.first_ac_time; k.times_desc.push_back(ps.first_ac_time);} } sort(k.times_desc.begin(), k.times_desc.end(), greater<int>()); return k; }
static RankingKey key_frozen(const TeamFreeze &tf){ RankingKey k; for(size_t i=0;i<tf.pre_solved.size();++i){ if(tf.pre_solved[i]){ ++k.solved; k.penalty += 1LL*20*tf.pre_wrong[i] + tf.pre_first_ac_time[i]; k.times_desc.push_back(tf.pre_first_ac_time[i]); } } sort(k.times_desc.begin(), k.times_desc.end(), greater<int>()); return k; }

static bool better(const RankingKey&a,const string&an,const RankingKey&b,const string&bn){ if(a.solved!=b.solved) return a.solved>b.solved; if(a.penalty!=b.penalty) return a.penalty<b.penalty; for(size_t i=0;i<a.times_desc.size()&&i<b.times_desc.size();++i){ if(a.times_desc[i]!=b.times_desc[i]) return a.times_desc[i]<b.times_desc[i]; } return an<bn; }

static vector<string> order_unfrozen(const SystemState&S){ vector<string> v; v.reserve(S.teams.size()); for(auto &kv:S.teams) v.push_back(kv.first); sort(v.begin(), v.end(), [&](const string&a,const string&b){ return better(key_unfrozen(S.teams.at(a),S.m), a, key_unfrozen(S.teams.at(b),S.m), b); }); return v; }
static vector<string> order_frozen(const SystemState&S){ vector<string> v; v.reserve(S.teams.size()); for(auto &kv:S.teams) v.push_back(kv.first); sort(v.begin(), v.end(), [&](const string&a,const string&b){ return better(key_frozen(perTeamFreeze.at(a)), a, key_frozen(perTeamFreeze.at(b)), b); }); return v; }

static void print_board_unfrozen(const SystemState&S,const vector<string>&ord,ostream&out){ unordered_map<string,int> pos; for(size_t i=0;i<ord.size();++i) pos[ord[i]]=(int)i+1; for(const auto&nm:ord){ const Team&t=S.teams.at(nm); RankingKey k=key_unfrozen(t,S.m); out<<nm<<' '<<pos[nm]<<' '<<k.solved<<' '<<k.penalty; for(int i=0;i<S.m;++i){ out<<' '; const auto&ps=t.probs[i]; if(ps.solved){ if(ps.wrong_before_ac==0) out<<'+'; else out<<'+'<<ps.wrong_before_ac; } else { if(ps.wrong_before_ac==0) out<<'.'; else out<<'-'<<ps.wrong_before_ac; } } out<<"\n"; } }
static void print_board_frozen(const SystemState&S,const vector<string>&ord,ostream&out){ unordered_map<string,int> pos; for(size_t i=0;i<ord.size();++i) pos[ord[i]]=(int)i+1; for(const auto&nm:ord){ const TeamFreeze&tf=perTeamFreeze.at(nm); RankingKey k=key_frozen(tf); out<<nm<<' '<<pos[nm]<<' '<<k.solved<<' '<<k.penalty; for(int i=0;i<S.m;++i){ out<<' '; if(tf.pre_solved[i]){ int w=tf.pre_wrong[i]; if(w==0) out<<'+'; else out<<'+'<<w; } else { int x=tf.pre_wrong[i]; int y=tf.freeze_submits[i]; if(y>0){ if(x==0) out<<"0/"<<y; else out<<'-'<<x<<'/'<<y; } else { if(x==0) out<<'.'; else out<<'-'<<x; } } } out<<"\n"; } }

static void init_freeze(const SystemState&S){ perTeamFreeze.clear(); for(const auto &kv:S.teams){ const Team&t=kv.second; TeamFreeze tf; tf.pre_solved.assign(S.m,false); tf.pre_wrong.assign(S.m,0); tf.pre_first_ac_time.assign(S.m,0); tf.freeze_submits.assign(S.m,0); for(int i=0;i<S.m;++i){ const auto &ps=t.probs[i]; if(ps.solved){ tf.pre_solved[i]=true; tf.pre_wrong[i]=ps.wrong_before_ac; tf.pre_first_ac_time[i]=ps.first_ac_time; } else { tf.pre_wrong[i]=ps.wrong_before_ac; } } perTeamFreeze.emplace(kv.first, std::move(tf)); } }

int main(){ ios::sync_with_stdio(false); cin.tie(nullptr); SystemState S; string cmd; while (cin>>cmd){ if(cmd=="ADDTEAM"){ string name; cin>>name; if(S.started){ cout<<"[Error]Add failed: competition has started.\n"; } else { if(S.teams.count(name)) cout<<"[Error]Add failed: duplicated team name.\n"; else { Team t; t.name=name; S.teams.emplace(name, std::move(t)); cout<<"[Info]Add successfully.\n"; } } }
 else if(cmd=="START"){ string tmp; cin>>tmp; int duration; cin>>duration; string tmp2; cin>>tmp2; int m; cin>>m; if(S.started){ cout<<"[Error]Start failed: competition has started.\n"; } else { S.started=true; S.duration=duration; S.m=m; for(auto &kv:S.teams) kv.second.probs.assign(m, ProblemState()); cout<<"[Info]Competition starts.\n"; } }
 else if(cmd=="SUBMIT"){ string prob; cin>>prob; string BY; cin>>BY; string name; cin>>name; string WITH; cin>>WITH; string status; cin>>status; string AT; cin>>AT; int tm; cin>>tm; auto it=S.teams.find(name); if(it==S.teams.end()) continue; Team &t=it->second; Submission s{pidx(prob[0]), status, tm}; t.submissions.push_back(s); int i=s.prob; auto &ps=t.probs[i]; if(!ps.solved){ if(status=="Accepted"){ ps.solved=true; ps.first_ac_time=tm; } else { ps.wrong_before_ac++; } } if(S.frozen){ TeamFreeze &tf=perTeamFreeze[name]; if(tf.pre_solved.empty()){ tf.pre_solved.assign(S.m,false); tf.pre_wrong.assign(S.m,0); tf.pre_first_ac_time.assign(S.m,0); tf.freeze_submits.assign(S.m,0); } if(!tf.pre_solved[i]) tf.freeze_submits[i]++; } }
 else if(cmd=="FLUSH"){ cout<<"[Info]Flush scoreboard.\n"; if(!S.frozen) S.current_ranking=order_unfrozen(S); else S.current_ranking=order_frozen(S); }
 else if(cmd=="FREEZE"){ if(S.frozen){ cout<<"[Error]Freeze failed: scoreboard has been frozen.\n"; } else { S.frozen=true; init_freeze(S); cout<<"[Info]Freeze scoreboard.\n"; } }
 else if(cmd=="SCROLL"){ if(!S.frozen){ cout<<"[Error]Scroll failed: scoreboard has not been frozen.\n"; } else { cout<<"[Info]Scroll scoreboard.\n"; S.current_ranking=order_frozen(S); print_board_frozen(S,S.current_ranking,cout); while(true){ string chosen; int oldPos=-1; for(int i=(int)S.current_ranking.size()-1;i>=0;--i){ const string &nm=S.current_ranking[i]; const TeamFreeze &tf=perTeamFreeze[nm]; bool has=false; for(int j=0;j<S.m;++j) if(!tf.pre_solved[j] && tf.freeze_submits[j]>0){ has=true; break; } if(has){ chosen=nm; oldPos=i+1; break; } } if(chosen.empty()) break; int prob=-1; TeamFreeze &tf=perTeamFreeze[chosen]; for(int j=0;j<S.m;++j) if(!tf.pre_solved[j] && tf.freeze_submits[j]>0){ prob=j; break; } if(prob==-1) break; const ProblemState &ps=S.teams.at(chosen).probs[prob]; tf.freeze_submits[prob]=0; if(ps.solved){ tf.pre_solved[prob]=true; tf.pre_wrong[prob]=ps.wrong_before_ac; tf.pre_first_ac_time[prob]=ps.first_ac_time; } auto newOrder=order_frozen(S); int newPos=-1; for(int i=0;i<(int)newOrder.size();++i) if(newOrder[i]==chosen){ newPos=i+1; break; } if(newPos!=-1 && newPos<oldPos){ string replaced=S.current_ranking[newPos-1]; RankingKey k=key_frozen(tf); cout<<chosen<<' '<<replaced<<' '<<k.solved<<' '<<k.penalty<<"\n"; } S.current_ranking.swap(newOrder); }
 S.frozen=false; S.current_ranking=order_unfrozen(S); print_board_unfrozen(S,S.current_ranking,cout); } }
 else if(cmd=="QUERY_RANKING"){ string name; cin>>name; auto it=S.teams.find(name); if(it==S.teams.end()){ cout<<"[Error]Query ranking failed: cannot find the team.\n"; } else { cout<<"[Info]Complete query ranking.\n"; if(S.frozen) cout<<"[Warning]Scoreboard is frozen. The ranking may be inaccurate until it were scrolled.\n"; if(S.current_ranking.empty()){ vector<string> v; v.reserve(S.teams.size()); for(auto &kv:S.teams) v.push_back(kv.first); sort(v.begin(), v.end()); S.current_ranking=v; } int rk=-1; for(int i=0;i<(int)S.current_ranking.size();++i) if(S.current_ranking[i]==name){ rk=i+1; break; } if(rk==-1){ auto ord = S.frozen? order_frozen(S) : order_unfrozen(S); for(int i=0;i<(int)ord.size();++i) if(ord[i]==name){ rk=i+1; break; } } cout<<name<<" NOW AT RANKING "<<rk<<"\n"; } }
 else if(cmd=="QUERY_SUBMISSION"){ string name; cin>>name; string WHERE; cin>>WHERE; string PROBLEM; cin>>PROBLEM; string AND; cin>>AND; string STATUS; cin>>STATUS; auto it=S.teams.find(name); if(it==S.teams.end()){ cout<<"[Error]Query submission failed: cannot find the team.\n"; } else { cout<<"[Info]Complete query submission.\n"; string pf=PROBLEM.substr(PROBLEM.find('=')+1); string sf=STATUS.substr(STATUS.find('=')+1); const auto &subs=it->second.submissions; bool found=false; Submission last{}; for(int i=(int)subs.size()-1;i>=0;--i){ const auto &s=subs[i]; bool okp=(pf=="ALL" || s.prob==pidx(pf[0])); bool oks=(sf=="ALL" || s.status==sf); if(okp && oks){ last=s; found=true; break; } } if(!found) cout<<"Cannot find any submission.\n"; else { char pc='A'+last.prob; cout<<name<<' '<<pc<<' '<<last.status<<' '<<last.time<<"\n"; } } }
 else if(cmd=="END"){ cout<<"[Info]Competition ends.\n"; break; }
 else { string rest; getline(cin, rest); }
 }
 return 0; }
