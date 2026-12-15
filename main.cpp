    #include <iostream>
    #include <fstream>
    #include <sstream>
    #include <string>
    #include <vector>
    #include <iomanip>
    #include <cmath>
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
    int main(){
        vector<Candle> data = loadCSV("data/sample.csv");
        if (data.empty()){
            cout << "No data loaded.\n";
            return 1;
        }
        SMACrossover sma(2, 4);
        Backtester bt(100000.0, 0.001);
        bt.run(data, sma);
        cout << fixed << setprecision(2);
        for(const Trade& t : bt.getTrades()){
            cout << "BUY " << t.entryDate << " at " << t.entryPrice << ", SELL " << t.exitDate << " at " << t.exitPrice
                 << ", Shares: " << t.shares << ", PnL: " << t.pnl << "\n";
        }
        cout << "Starting Cash: " << bt.getStartingCash() << ", Ending Cash: " << bt.getEquity().back() << "\n";

    }