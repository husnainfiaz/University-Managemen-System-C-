#include <sqlite3.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
struct Field { string name, label; char type; bool optional = false; };
struct Table { string name, label; vector<Field> fields; };
const vector<Table> tables = {
 {"students","Students",{{"roll_no","Roll number",'s'},{"name","Full name",'s'},{"email","Email",'s',true},{"department","Department",'s'},{"semester","Semester (1-12)",'i'}}},
 {"faculty","Faculty",{{"staff_no","Staff number",'s'},{"name","Full name",'s'},{"email","Email",'s',true},{"department","Department",'s'}}},
 {"courses","Courses",{{"code","Course code",'s'},{"title","Course title",'s'},{"credits","Credit hours (1-6)",'i'},{"faculty_id","Faculty ID",'i',true}}},
 {"enrollments","Enrollments & grades",{{"student_id","Student ID",'i'},{"course_id","Course ID",'i'},{"term","Term",'s'},{"marks","Marks (0-100)",'d',true}}},
 {"attendance","Attendance",{{"enrollment_id","Enrollment ID",'i'},{"day","Date (YYYY-MM-DD)",'s'},{"status","Present / Absent / Late / Excused",'s'}}},
 {"fees","Fees",{{"student_id","Student ID",'i'},{"term","Term",'s'},{"amount","Total fee (whole PKR)",'i'},{"paid","Paid (whole PKR)",'i'}}}
};
string trim(string s) { auto a=s.find_first_not_of(" \t\r\n"); if(a==string::npos)return "";return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1); }
string ask(const string& prompt) { cout<<prompt<<flush;string s;if(!getline(cin,s))throw runtime_error("End of input");return trim(s); }
long long integer(const string& s) { size_t n=0;auto v=stoll(s,&n);if(n!=s.size())throw runtime_error("Invalid integer");return v; }
double decimal(const string& s) { size_t n=0;auto v=stod(s,&n);if(n!=s.size()||!isfinite(v))throw runtime_error("Invalid decimal");return v; }
struct DB {
 sqlite3* db=nullptr;
 DB(const string& path,const string& schema) {
  if(sqlite3_open(path.c_str(),&db)!=SQLITE_OK){string e=db?sqlite3_errmsg(db):"Cannot open database";sqlite3_close(db);throw runtime_error(e);}
  try { sqlite3_busy_timeout(db,3000); exec("PRAGMA foreign_keys=ON"); ifstream in(schema);if(!in)throw runtime_error("Cannot open schema.sql; run from project directory");ostringstream buf;buf<<in.rdbuf();exec(buf.str()); } catch(...) {sqlite3_close(db);throw;}
 }
 ~DB(){sqlite3_close(db);} DB(const DB&)=delete; DB& operator=(const DB&)=delete;
 void exec(const string& sql){char* e=nullptr;if(sqlite3_exec(db,sql.c_str(),nullptr,nullptr,&e)!=SQLITE_OK){string msg=e?e:sqlite3_errmsg(db);sqlite3_free(e);throw runtime_error(msg);}}
 using Stmt=unique_ptr<sqlite3_stmt,decltype(&sqlite3_finalize)>;
 Stmt prepare(const string& sql){sqlite3_stmt* p=nullptr;if(sqlite3_prepare_v2(db,sql.c_str(),-1,&p,nullptr)!=SQLITE_OK)throw runtime_error(sqlite3_errmsg(db));return Stmt(p,sqlite3_finalize);}
 void check(int rc){if(rc!=SQLITE_OK)throw runtime_error(sqlite3_errmsg(db));}
 void bind(sqlite3_stmt* p,int i,const Field& f,const string& v){
  if(v.empty()&&!f.optional)throw runtime_error(f.label+" is required");
  if(v.empty()&&f.optional&&f.type!='s')check(sqlite3_bind_null(p,i));
  else if(f.type=='i')check(sqlite3_bind_int64(p,i,integer(v)));
  else if(f.type=='d')check(sqlite3_bind_double(p,i,decimal(v)));
  else check(sqlite3_bind_text(p,i,v.c_str(),-1,SQLITE_TRANSIENT));
 }
 void done(sqlite3_stmt* p){if(sqlite3_step(p)!=SQLITE_DONE)throw runtime_error(sqlite3_errmsg(db));}
 vector<vector<string>> query(const string& sql,const vector<string>& params={},bool header=true){
  auto p=prepare(sql);for(size_t i=0;i<params.size();++i)check(sqlite3_bind_text(p.get(),i+1,params[i].c_str(),-1,SQLITE_TRANSIENT));
  vector<vector<string>> rows; int cols=sqlite3_column_count(p.get());
  if(header){vector<string> h;for(int i=0;i<cols;++i)h.emplace_back(sqlite3_column_name(p.get(),i));rows.push_back(h);}
  int rc;while((rc=sqlite3_step(p.get()))==SQLITE_ROW){vector<string> r;for(int i=0;i<cols;++i){auto val=sqlite3_column_text(p.get(),i);r.emplace_back(val?reinterpret_cast<const char*>(val):"");}rows.push_back(r);}if(rc!=SQLITE_DONE)throw runtime_error(sqlite3_errmsg(db));return rows;
 }
 void save(const Table& t,const vector<string>& values,long long id=0){
  string sql;if(id){sql="UPDATE "+t.name+" SET ";for(size_t i=0;i<t.fields.size();++i)sql+=(i?",":"")+t.fields[i].name+"=?";sql+=" WHERE id=?";}else{sql="INSERT INTO "+t.name+" (";string marks;for(size_t i=0;i<t.fields.size();++i){sql+=(i?",":"")+t.fields[i].name;marks+=(i?",?":"?");}sql+=") VALUES ("+marks+")";}
  auto p=prepare(sql);for(size_t i=0;i<t.fields.size();++i)bind(p.get(),i+1,t.fields[i],values.at(i));if(id)check(sqlite3_bind_int64(p.get(),t.fields.size()+1,id));done(p.get());if(id&&sqlite3_changes(db)==0)throw runtime_error("Record not found");
 }
 void remove(const Table& t,long long id){auto p=prepare("DELETE FROM "+t.name+" WHERE id=?");check(sqlite3_bind_int64(p.get(),1,id));done(p.get());if(!sqlite3_changes(db))throw runtime_error("Record not found");}
};
void display(const vector<vector<string>>& rows){if(rows.size()<=1){cout<<"No records.\n";return;}vector<size_t> widths(rows[0].size(),0);for(auto& r:rows)for(size_t i=0;i<r.size();++i)widths[i]=max(widths[i],min<size_t>(32,r[i].size()));for(size_t j=0;j<rows.size();++j){for(size_t i=0;i<widths.size();++i){string v=rows[j][i];if(v.size()>widths[i])v=v.substr(0,widths[i]-3)+"...";cout<<left<<setw(widths[i]+2)<<v;}cout<<'\n';if(j==0){for(auto w:widths)cout<<string(w,'-')<<"  ";cout<<'\n';}}cout<<rows.size()-1<<" record(s)\n";}
void csv(const vector<vector<string>>& rows,const string& path){ofstream out(path);if(!out)throw runtime_error("Cannot open export file");for(auto& r:rows){for(size_t i=0;i<r.size();++i){if(i)out<<',';string v=r[i];auto s=trim(v);if(!s.empty()&&string("=+-@").find(s[0])!=string::npos)v="'"+v;out<<'"';for(char c:v){if(c=='"')out<<'"';out<<c;}out<<'"';}out<<'\n';}if(!out)throw runtime_error("Export failed");cout<<"Exported to "<<path<<'\n';}
void module(DB& db,const Table& t){while(cin){cout<<"\n=== "<<t.label<<" ===\n1 List  2 Search  3 Add  4 Edit  5 Delete  6 Export CSV  0 Back\n";auto c=ask("Choice: ");try{
 if(c=="0")return;
 if(c=="1")display(db.query("SELECT * FROM "+t.name+" ORDER BY id"));
 else if(c=="2"){auto q=ask("Search text: ");string sql="SELECT * FROM "+t.name+" WHERE instr(lower(CAST(id AS TEXT)),lower(?))>0";vector<string> params{q};for(auto& f:t.fields){sql+=" OR instr(lower(CAST("+f.name+" AS TEXT)),lower(?))>0";params.push_back(q);}display(db.query(sql+" ORDER BY id",params));}
 else if(c=="3"||c=="4"){long long id=0;vector<string> old,values;if(c=="4"){id=integer(ask("Record ID: "));if(id<=0)throw runtime_error("ID must be positive");auto r=db.query("SELECT * FROM "+t.name+" WHERE id=?",{to_string(id)},false);if(r.empty())throw runtime_error("Record not found");old=r[0];}for(size_t i=0;i<t.fields.size();++i){auto& f=t.fields[i];string label=f.label+(f.optional?" (optional)":"");if(id)label+=" ["+old[i+1]+"] (Enter keeps, /clear clears optional)";auto v=ask(label+": ");if(id&&v.empty())v=old[i+1];else if(id&&v=="/clear"&&f.optional)v="";values.push_back(v);}db.save(t,values,id);cout<<"Record saved.\n";}
 else if(c=="5"){auto id=integer(ask("Record ID: "));if(ask("Type DELETE to confirm: ")=="DELETE"){db.remove(t,id);cout<<"Deleted.\n";}}
 else if(c=="6"){auto path=ask("Output CSV path: ");if(ifstream(path)&&ask("Overwrite? Type YES: ")!="YES")continue;csv(db.query("SELECT * FROM "+t.name+" ORDER BY id"),path);}
 else cout<<"Invalid choice.\n";
 }catch(const exception& e){cout<<"Error: "<<e.what()<<'\n';}}}
void dashboard(DB& db){cout<<"\n=== Overview ===\n";for(auto& t:tables)cout<<left<<setw(24)<<t.label<<db.query("SELECT count(*) FROM "+t.name,{},false)[0][0]<<'\n';cout<<"Outstanding fees (PKR): "<<db.query("SELECT COALESCE(SUM(amount-paid),0) FROM fees",{},false)[0][0]<<'\n';}
void report(DB& db,const string& view){auto rows=db.query("SELECT * FROM "+view+" ORDER BY roll_no,term");display(rows);if(ask("Export CSV? (y/N): ")=="y"){auto p=ask("Output path: ");if(ifstream(p)&&ask("Overwrite? Type YES: ")!="YES")return;csv(rows,p);}}
int main(int argc,char** argv){try{DB db(argc>1?argv[1]:"university.db",argc>2?argv[2]:"schema.sql");cout<<"UNIMANAGE | C++ UNIVERSITY MANAGEMENT SYSTEM\n";while(cin){cout<<"\n1 Overview\n";for(size_t i=0;i<tables.size();++i)cout<<i+2<<" "<<tables[i].label<<'\n';cout<<"8 Academic report\n9 Fee report\n0 Exit\n";string c=ask("Choice: ");try{if(c=="0")break;if(c=="1")dashboard(db);else if(c=="8")report(db,"student_results");else if(c=="9")report(db,"fee_report");else{auto n=integer(c);if(n>=2&&n<=7)module(db,tables[n-2]);else cout<<"Invalid choice.\n";}}catch(const exception& e){cout<<"Error: "<<e.what()<<'\n';}}cout<<"Goodbye.\n";}catch(const exception& e){if(cin.eof())return 0;cerr<<"Fatal: "<<e.what()<<'\n';return 1;}return 0;}
