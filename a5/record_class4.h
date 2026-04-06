/* This is a skeleton code for two-pass multi-way sorting, you can make modifications as long as you meet 
   all question requirements*/  
/* This record_class4.h contains the class Records, which can be used to store tuples from Employee_p1.csv */
#include <bits/stdc++.h>

using namespace std;

class Records{
    public:
    
    struct EmpRecord {
        int id;
        string name;
        string bio;
        int manager_id;
    }emp_record;

    /*** You can add more variables if you want below ***/
    int no_values = 0; //You can use this to check if there are any more tuples

    string serialize() const {
        ostringstream oss;
        int name_len = emp_record.name.size();
        int bio_len = emp_record.bio.size();

        // Entries
        oss.write(reinterpret_cast<const char*>(&name_len), sizeof(name_len)); // // Writes the size of the Name in binary format.
        oss.write(reinterpret_cast<const char*>(&bio_len), sizeof(bio_len)); // // Writes the size of the Bio in binary format.
        oss.write(reinterpret_cast<const char*>(&emp_record.id), sizeof(emp_record.id)); // Writes the binary representation of the ID.
        oss.write(reinterpret_cast<const char*>(&emp_record.manager_id), sizeof(emp_record.manager_id)); // Writes the binary representation of the Manager id
        oss.write(emp_record.name.c_str(), emp_record.name.size()); // writes the name in binary form
        oss.write(emp_record.bio.c_str(), emp_record.bio.size()); // writes bio in binary form
        return oss.str();
    }

    static Records deserialize(char* record_data) {
        vector<int> int_values(4);
        int offset = 0;
        // Get locations of where each section starts from record
        for (int i = 0; i < 4; i++)
        {
            memcpy(&int_values[i], record_data + offset, sizeof(int));
            offset += sizeof(int);
        }
        // 0 = name_len, 1 = bio_len, 2 = id, 3 = manager_id

        // Read in name and bio
        string name, bio;
        name.resize(int_values[0]);
        bio.resize(int_values[1]);
        memcpy(&name[0], record_data + offset, int_values[0]); // Read name
        offset += int_values[0];
        memcpy(&bio[0], record_data + offset, int_values[1]); // Read bio

        // Create and return record based on fields
        Records record;
        record.emp_record.id = int_values[2];
        record.emp_record.manager_id = int_values[3];
        record.emp_record.name = name;
        record.emp_record.bio = bio;
        //cout << "Deserialized record id: " << int_values[2] << endl;
        //cout << "Name: " << name << endl;

        return record;
    }
};

// Grab a single block from the Employee_p1.csv file and put it inside the EmpRecord structure of the Records Class
Records Grab_Emp_Record(fstream &empin) {
    string line, word;
    Records emp;
    if (getline(empin, line, '\n')) {  // grab entire line
        stringstream s(line); // turn line into a stream

        getline(s, word,',');
        emp.emp_record.id = stoi(word);
        getline(s, word, ',');
        emp.emp_record.name = word;
        getline(s, word, ',');
        emp.emp_record.bio = word;
        getline(s, word, ',');
        emp.emp_record.manager_id = stoi(word);

        return emp;
    } else {
        emp.no_values = -1;
        return emp;
    }
}