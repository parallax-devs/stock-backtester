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
    class Strategy {
    public:
        virtual ~Strategy() = default;
        virtual void prepare(const vector<Candle>& data) = 0;
        virtual int signal(int i) const = 0;
    };
    class SMACrossover : public Strategy {
    private:
        int fastWindow;
        int slowWindow;
        vector<double> fast;
        vector<double> slow;
    public:
        SMACrossover(int fastW, int slowW) : fastWindow(fastW), slowWindow(slowW) {}
        void prepare(const vector<Candle>& data) override {
            fast = movingAverage(data, fastWindow);
            slow = movingAverage(data, slowWindow);
        }
        int signal(int i) const override {
            if (i<slowWindow){
                return 0;
            }
            bool wasBelow = fast[i-1] <= slow[i-1];
            bool isAbove = fast[i] > slow[i];
            bool wasAbove = fast[i-1] >= slow[i-1];
            bool isBelow = fast[i] < slow[i];
            if (wasBelow && isAbove) return 1;
            if (wasAbove && isBelow) return -1;
            return 0;
        }
    };
    int main(){
        vector<Candle> data = loadCSV("data/sample.csv");
        if (data.empty()){
            cout << "No data loaded.\n";
            return 1;
        }
        SMACrossover sma(2, 4);
        Strategy& strategy = sma;
        strategy.prepare(data);
        for (int i=0; i<static_cast<int>(data.size()); i++){
            int s = strategy.signal(i);
            if(s == 1) cout << data[i].date << " BUY at " << data[i].close << "\n";
            else if (s == -1) cout << data[i].date << " SELL at " << data[i].close << "\n";
        }
        return 0;

    }