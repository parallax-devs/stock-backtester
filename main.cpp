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
    vector<double> movingAverage(const vector<Candle>& data, int window){
        int n=static_cast<int>(data.size());
        vector<double> sma(n, 0.0);
        if (window <= 0 || window > n) return sma;
        double sum = 0.0;
        for(int i=0; i<n; i++){
            sum+=data[i].close;
            if (i >= window) sum -= data[i-window].close;
            if (i >= window - 1) sma[i] = sum / window;
        }
        return sma;
    }
    int main(){
        vector<Candle> data = loadCSV("data/sample.csv");
        if (data.empty()){
            cout << "No data loaded.\n";
            return 1;
        }
        cout << "Loaded " << data.size() << " days\n\n";
        int window=4;
        vector<double> sma = movingAverage(data, window);
        cout << "Date    Close   SMA(" << window << ")\n";
        for(int i=0; i<static_cast<int>(data.size()); i++){
            cout << data[i].date << "  " << setw(6) << data[i].close << " ";
            if(i>=window-1){
                cout << setw(6) << sma[i] << "\n";
            } else {
                cout << "   N/A\n";
            }
        }
        return 0;

    }