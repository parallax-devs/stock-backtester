#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
using namespace std;
struct Candle {
    string date;
    double open, high, low, close;
    long long volume;
};
vector<Candle> loadCSV(const string& filename){
    vector<Candle> data;
    ifstream file(filename);
    if(!file.is_open()){
        cerr << "Error: could not open " << filename << "\n";
        return data;
    }
    string line;
    getline(file,line);
    while (getline(file, line)){
        stringstream ss(line);
        string field;
        Candle c;
        try{
            getline(ss, c.date, ',');
            getline(ss, field, ','); c.open   = stod(field);
            getline(ss, field, ','); c.high   = stod(field);
            getline(ss, field, ','); c.low    = stod(field);
            getline(ss, field, ','); c.close  = stod(field);
            getline(ss, field, ','); c.volume = stoll(field);
        } catch (...){
            continue;
        }
        data.push_back(c);
    }
    return data;
}
int main(){
    vector<Candle> data = loadCSV("data/sample.csv");
    if (data.empty()){
        cout << "No data loaded.\n";
        return 1;
    }
    cout << "Loaded " << data.size() << " days\n";
    cout << "First day: " << data[0].date << " open = " << data[0].open << "\n";
    cout << "Last day: " << data.back().date << " open = " << data.back().open << "\n";
    for (const auto& c : data){
        cout << "date: " << c.date << ", close: " << c.close << "\n";
    }
    return 0;

}