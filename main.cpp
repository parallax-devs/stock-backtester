    #include <iostream>
    #include <fstream>
    #include <sstream>
    #include <string>
    #include <vector>
    #include <iomanip>
    #include <cmath>
    #include <filesystem>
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
    struct Trade{
        string entryDate, exitDate;
        double entryPrice, exitPrice;
        long long shares;
        double pnl;
    };
    class BuyAndHold : public Strategy {
    public:
        void prepare(const vector<Candle>&) override{}
        int signal(int i) const override{
            return(i==0) ? 1:0;
        }
    };

    class Backtester {
    private:
        double startingCash;
        double costRate;
        double cash;
        long long shares;
        string entryDate;
        double entryPrice;
        double entryCost;
        vector<Trade> trades;
        vector<double> equity;
        
        void buy(const string& date, double price){
            long long qty = static_cast<long long>(floor(cash/(price*(1+costRate))));
            if (qty <= 0) return;
            double amount = qty * price;
            double fee = amount * costRate;
            cash -= (amount + fee);
            shares = qty;
            entryDate = date;
            entryPrice = price;
            entryCost = fee+amount;
        }
        void sell(const string& date, double price){
            double amount = shares * price;
            double fee = amount * costRate;
            cash += (amount - fee);
            double pnl = (amount - fee) - entryCost;
            trades.push_back({entryDate, date, entryPrice, price, shares, pnl});
            shares = 0;
        }
    public:
        Backtester(double startCash, double cost)
        : startingCash(startCash), costRate(cost), cash(startCash), shares(0), entryPrice(0), entryCost(0) {}
        void run(const vector<Candle>& data, Strategy& strategy){
            strategy.prepare(data);
            int n = static_cast<int>(data.size());
            int pending = 0;
            for(int i=0; i<n; i++){
                if (pending == 1 && shares == 0){
                    buy(data[i].date, data[i].open);
                }else if (pending == -1 && shares > 0){
                    sell(data[i].date, data[i].open);
                }
                equity.push_back(cash + shares * data[i].close);
                pending = strategy.signal(i);
            }
        if (shares > 0){
            sell(data[n-1].date, data[n-1].close);
            equity.back() = cash;
        }
    }
    const vector<Trade>& getTrades() const {return trades;}
    const vector<double>& getEquity() const {return equity;}
    double getStartingCash() const {return startingCash;}
};
struct Results{
    double totalReturn;
    int numTrades;
    double winRate;
    double maxDrawdown;
    vector <double> equity;
};
Results analyze(const Backtester & bt){
    Results r;
    const vector<double>& eq = bt.getEquity();
    const vector<Trade>& trades = bt.getTrades();
    double start = bt.getStartingCash();
    double finalValue = eq.back();
    r.totalReturn = (finalValue - start) / start * 100;
    r.numTrades = static_cast<int>(trades.size());
    int wins = 0;
    for (const Trade& t : trades){
        if(t.pnl > 0) wins ++;
    }
    r.winRate = (r.numTrades > 0) ? 100.0 * wins / r.numTrades : 0.0;
    double peak = start;
    double maxDD = 0.0;
    for (double value : eq){
        if(value > peak) peak = value;
        double dd = (peak - value) / peak * 100.0;
        if(dd>maxDD) maxDD = dd;
    }
    r.maxDrawdown = maxDD;
    r.equity = eq;
    return r;
}

void printResults(const string& name, const Results& r){
    cout << "\n=== " << name << " ===\n";
    cout << "Total return:  " << r.totalReturn << "%\n";
    cout << "Trades:        " << r.numTrades << "\n";
    cout << "Win rate:      " << r.winRate << "%\n";
    cout << "Max drawdown:  " << r.maxDrawdown << "%\n";
}

void exportEquity( const string& filename, const vector<Candle>& data, const vector<string>& names, const vector<Results>& results){
    ofstream out(filename);
    if(!out.is_open()){
        cerr << "Error: could not write " << filename << "\n";
        return;
    }
    out << fixed << setprecision(2);
    out << "Date";
    for(int i = 0; i < static_cast<int>(data.size()); i++){
        out << data[i].date;
        for(const Results& r : results){
            out << data[i].date;
        }
    out << "\n"
    }
    cout << "\nSaved equity curves to " << filename << "\n";
}

string stockName(const string& path){
    size_t slash = path.find_last_of("/\\");
    size_t start = (slash == string:npos) ? 0 : slash + 1;
    size_t dot = path.find_last_of(".");
    if (dot == string::npos || dot < start) dot = path.size();
    return path.substr(start, dot - start);
}

    int main(int argc, char* argv[]){
        string filename = (argc > 1) ? argv[1] : "data/sample.csv";
        int fastW = (argc > 2) ? stoi(argv[2]) : 10;
        int slowW = (argc > 3) ? stoi(argv[3]) : 50;

        vector<Candle> data = loadCSV(filename);
        if (data.empty()){
            if(data.empty()){
                cout << "No data loaded.\n";
                return 1;
            }
        cout << "Loaded " << data.size() << "days from " << filename << " (" << data[0].date << "to" << data.back().date << ")\n";  
        }
    SMACrossover sma(fastW, slowW);
    Backtester smaTest(100000.0, 0.001);
    smaTest.run(data, sma);

    BuyAndHold hold;
    Backtester holdTest(100000.0, 0.001);
    holdTest.run(data, hold);

    for (const Trade& t : smaTest.getTrades()) {
        cout << "BUY  " << t.entryDate << " at " << t.entryPrice
             << "  ->  SELL " << t.exitDate << " at " << t.exitPrice
             << "  | " << t.shares << " shares, P&L = " << t.pnl << "\n";
    }

    Results smaResults = analyze(smaTest);
    Results holdResults = analyze(holdTest);
    printResults("SMA Crossover (" + to_string(fastW) + ", " + to_string(slowW) + ")python scripts/download_data.py RELIANCE.NS", smaResults);
    printResults("Buy and Hold", holdResults);

    double diff = smaResults.totalReturn - holdResults.totalReturn;
    cout << "\nStrategy vs buy and hold: " << (diff >= 0 ? "+" : "") << diff << "%\n";
    if (diff > 0) {
        cout << "The strategy BEAT buy and hold.\n";
    } else {
        cout << "The strategy did NOT beat buy and hold.\n";
    }
    filesystem::create_directories("results");
    string_outfile = "results/" + stockName(filename) + "_equity.csv";
    exportEquity(outFile, data, {"SMA", "RSI", "BuyAndHold"}, {smaResults, rsiResults, holdResults});
    return 0;
}