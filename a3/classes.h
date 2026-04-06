/*** This is just a Skeleton/Starter Code for the External Storage Assignment. This is by no means absolute, in terms of assignment approach/ used functions, etc. ***/
/*** You may modify any part of the code, as long as you stick to the assignments requirements we do not have any issue ***/

// Include necessary standard library headers
#include <string>
#include <vector>
#include <string>
#include <iostream>
#include <sstream>
#include <bitset>
using namespace std; // Include the standard namespace

class Record {
public:
    int id, manager_id; // Employee ID and their manager's ID
    std::string bio, name; // Fixed length string to store employee name and biography

    Record(vector<std::string> &fields) {
        id = stoi(fields[0]);
        name = fields[1];
        bio = fields[2];
        manager_id = stoi(fields[3]);
    }

    //You may use this for debugging / showing the record to standard output. 
    void print() {
        cout << "\tID: " << id << "\n";
        cout << "\tNAME: " << name << "\n";
        cout << "\tBIO: " << bio << "\n";
        cout << "\tMANAGER_ID: " << manager_id << "\n";
    }

    // Function to get the size of the record
    int get_size() {
        // sizeof(int) is for name/bio size() in serialize function
        // sizeof(int) * 6 for indices of where sections begin and records end
        return (sizeof(int) * 6) + sizeof(id) + sizeof(manager_id) + sizeof(int) + name.size() + sizeof(int) + bio.size();
    }

    // Take a look at Figure 9.9 and read the Section 9.7.2 [Record Organization for Variable Length Records]
    // TODO: Consider using a delimiter in the serialize function to separate these items for easier parsing.
    string serialize() const {
        ostringstream oss;
        int name_len = name.size();
        int bio_len = bio.size();
        // Indices for where entries start, and where record ends
        int id_start = sizeof(int) * 6;
        int mang_start = id_start + sizeof(id);
        int name_len_start = mang_start + sizeof(manager_id);
        int name_start = name_len_start + sizeof(int);
        int bio_len_start = name_start + name.size();
        int bio_start = bio_len_start + sizeof(int);
        //int record_end = bio_start + bio.size();
        // Indices
        oss.write(reinterpret_cast<const char*>(&id_start), sizeof(id_start)); // Writes the binary representation of the ID index
        oss.write(reinterpret_cast<const char*>(&mang_start), sizeof(mang_start)); // Writes the binary representation of the Manager id index
        oss.write(reinterpret_cast<const char*>(&name_len_start), sizeof(name_len_start)); // Writes the binary representation of the name len index
        oss.write(reinterpret_cast<const char*>(&name_start), sizeof(name_start)); // Writes the binary representation of the name index
        oss.write(reinterpret_cast<const char*>(&bio_len_start), sizeof(bio_len_start)); // Writes the binary representation of the bio len index
        oss.write(reinterpret_cast<const char*>(&bio_start), sizeof(bio_start)); // Writes the binary representation of the bio index
        //oss.write(reinterpret_cast<const char*>(&record_end), sizeof(record_end)); // Writes the binary representation of the record end index
        // Entries
        oss.write(reinterpret_cast<const char*>(&id), sizeof(id)); // Writes the binary representation of the ID.
        oss.write(reinterpret_cast<const char*>(&manager_id), sizeof(manager_id)); // Writes the binary representation of the Manager id
        oss.write(reinterpret_cast<const char*>(&name_len), sizeof(name_len)); // // Writes the size of the Name in binary format.
        oss.write(name.c_str(), name.size()); // writes the name in binary form
        oss.write(reinterpret_cast<const char*>(&bio_len), sizeof(bio_len)); // // Writes the size of the Bio in binary format. 
        oss.write(bio.c_str(), bio.size()); // writes bio in binary form
        return oss.str();
    }

    static Record deserialize(string record_data) {
        vector<int> starts(7);
        int offset = 0;
        // Get locations of where each section starts from record
        for (int i = 0; i < 7; i++)
        {
            memcpy(&starts[i], record_data.c_str() + offset, sizeof(int));
            offset += sizeof(int);
        }

        // Read length of name and bio
        int name_len, bio_len;
        memcpy(&name_len, record_data.c_str() + starts[2], sizeof(int));
        memcpy(&bio_len, record_data.c_str() + starts[4], sizeof(int));

        // Read id, name, bio, manager_id into fields
        vector<string> fields;
        int id, manager_id;
        string name, bio;
        name.resize(name_len * sizeof(char));
        bio.resize(bio_len * sizeof(char));
        memcpy(&id, record_data.c_str() + starts[0], sizeof(int)); // Read id
        fields.push_back(to_string(id));
        memcpy(&name[0], record_data.c_str() + starts[3], name_len * sizeof(char)); // Read name
        fields.push_back(name);
        memcpy(&bio[0], record_data.c_str() + starts[5], bio_len * sizeof(char)); // Read bio
        fields.push_back(bio);
        memcpy(&manager_id, record_data.c_str() + starts[1], sizeof(int)); // Read manager id
        fields.push_back(to_string(manager_id));
        // Create and return record based on fields
        return Record(fields);
    }

};

class page{ // Take a look at Figure 9.7 and read Section 9.6.2 [Page organization for variable length records] 
public:
    vector <Record> records; // Data Area: Stores records. 
    vector <pair <int, int>> slot_directory; // This slot directory contains the starting position (offset), and size of the record. 
                                        
    int cur_size = 0; // holds the current size of the page
    int rec_size = 0; // holds how much of the page is records

    // helper function to reset buffer
    void reset_page() {
        cur_size = 0;
        rec_size = 0;
        records.clear();
        slot_directory.clear();
    }

    // Function to insert a record into the page
    bool insert_record_into_page(Record r) {
        int record_size = r.get_size();
        int slot_size = sizeof(int) * 2;
        if (cur_size + record_size + slot_size > 4096 - sizeof(int)) { //Check if page size limit exceeded, considering slot directory size
            return false; // Cannot insert the record into this page
        } else {
            records.push_back(r); // Record stored in current page
            cur_size += record_size; // Updating page size

            // TO_DO: update slot directory information
            slot_directory.push_back({rec_size, record_size}); // <record_offset, record_size>
            rec_size += record_size;
            cur_size += slot_size;

            return true;
        }
        

    }

    // Function to write the page to a binary file, i.e., EmployeeRelation.dat file
    void write_into_data_file(ostream& out) const { 
        
        char page_data[4096] = {0}; // Write the page contents (records and slot directory) into this char array so that the page can be written to the data file in one go.

        int offset = 0; // Used as an iterator to indicate where the next item should be stored. Section 9.6.2 contains information that will help you with the implementation.

        for (const auto& record : records) { // Writing the records into the page_data
            string serialized = record.serialize();

            memcpy(page_data + offset, serialized.c_str(), serialized.size());

            offset += serialized.size();
        }

        // TO_DO: Put a delimiter here to indicate slot directory starts from here 
        int slot_count = slot_directory.size();
        offset = 4096 - sizeof(int) - slot_count * 8;
        for (const auto& slots : slot_directory) { // TO_DO: Write the slot-directory information into page_data. You'll use slot-directory to retrieve record(s).
            int record_offset = slots.first;
            int record_size = slots.second;
            // Writing record_offset and record_size into page_data
            memcpy(page_data + offset, reinterpret_cast<const char*>(&record_offset), sizeof(record_offset)); // Writing record_offset into page_data
            offset += sizeof(record_offset);
            // Writing record_size into page_data
            memcpy(page_data + offset, reinterpret_cast<const char*>(&record_size), sizeof(record_size)); // Writing record_size into page_data
            offset += sizeof(record_size);

        }
        memcpy(page_data + 4096 - sizeof(int), &slot_count, sizeof(int));
        out.write(page_data, sizeof(page_data)); // Write the page_data to the EmployeeRelation.dat file 

    }

    // Read a page from a binary input stream, i.e., EmployeeRelation.dat file to populate a page object
    bool read_from_data_file(istream& in) {
        if (in.peek() == EOF)
            return false;
        char page_data[4096] = {0}; // Character array used to read 4 KB from the data file to your main memory. 
        in.read(page_data, 4096); // Read a page of 4 KB from the data file 


        streamsize bytes_read = in.gcount(); // used to check if 4KB was actually read from the data file
        if (bytes_read == 4096) {
            
            // TO_DO: You may process page_data (4 KB page) and put the information to the records and slot_directory (main memory).
            // TO_DO: You may modify this function to process the search for employee ID in the page you just loaded to main memory.
            int slot_count = 0;
            memcpy(&slot_count, page_data + 4096 - sizeof(int), sizeof(int));
            int slot_dir_start = 4096 - sizeof(int) - slot_count * 8; // Each slot entry is 8 bytes (2 * sizeof(int))

            slot_directory.clear();
            for (int i = 0; i < slot_count; i++) {
                int record_offset, record_size;

                memcpy(&record_offset, page_data + slot_dir_start + i*8, sizeof(int)); // Reading record_offset
                memcpy(&record_size, page_data + slot_dir_start + i*8 + sizeof(int), sizeof(int)); // Reading record_size
                slot_directory.push_back({record_offset, record_size}); // <record_offset, record_size>
            }

            // Reconstruct records
            records.clear();
            for (const auto& slot : slot_directory) {
                int record_offset = slot.first;
                int record_size = slot.second;

                string record_data(page_data + record_offset, record_size); // Extracting record data using offset and size
                Record r = Record::deserialize(record_data); // need to implement deserialize method in Record class
                records.push_back(r);
            }
            return true;
        }

        if (bytes_read > 0) { 
            cerr << "Incomplete read: Expected " << 4096 << " bytes, but only read " << bytes_read << " bytes." << endl;
        }

        return false;
    }
};

class StorageManager {

public:
    string filename;  // Name of the file (EmployeeRelation.dat) where we will store the Pages 
    fstream data_file; // fstream to handle both input and output binary file operations
    vector <page> buffer; // You can have maximum of 3 Pages.
    
    // Constructor that opens a data file for binary input/output; truncates any existing data file
    StorageManager(const string& filename) : filename(filename) {
        data_file.open(filename, ios::binary | ios::out | ios::in | ios::trunc);
        if (!data_file.is_open()) {  // Check if the data_file was successfully opened
            cerr << "Failed to open data_file: " << filename << endl;
            exit(EXIT_FAILURE);  // Exit if the data_file cannot be opened
        }
    }

    // Destructor closes the data file if it is still open
    ~StorageManager() {
        if (data_file.is_open()) {
            data_file.close();
        }
    }

    // Reads data from a CSV file and writes it to EmployeeRelation.dat
    void createFromFile(const string& csvFilename) {
        buffer.resize(3); // You can have maximum of 3 Pages.

        ifstream csvFile(csvFilename);  // Open the Employee.csv file for reading
        
        string line, name, bio;
        int id, manager_id;
        int page_number = 0; // Current page we are working on [at most 3 pages]

        while (getline(csvFile, line)) {   // Read each line from the CSV file, parse it, and create Employee objects
            stringstream ss(line);
            string item;
            vector<string> fields;

            while (getline(ss, item, ',')) {
                fields.push_back(item);
            }
            Record r = Record(fields);  //create a record object            

            if (!buffer[page_number].insert_record_into_page(r)) { // inserting that record object to the current page
                
                // Current page is full, move to the next page
                page_number++;
 
                if (page_number >= buffer.size()) {    // Checking if page limit has been reached.
                    
                    for (page& p : buffer) { // using write_into_data_file() to write the pages into the data file
                        p.write_into_data_file(data_file);
                        p.reset_page();
                    }
                    page_number = 0; // Starting again from page 0

                }
                buffer[page_number].insert_record_into_page(r); // Reattempting the insertion of record 'r' into the newly created page
            }
            
        }
        // Write end pages that don't get written if buffer isn't filled
        for (page& p : buffer) {
            if (!p.records.empty()) {
                p.write_into_data_file(data_file);
                p.reset_page();
            }
            else
                break; // Pages in buffer filled in order, can break at first empty
        }
        csvFile.close();  // Close the CSV file
    }

    // Searches for an Employee ID in EmployeeRelation.dat
    void findAndPrintEmployee(int searchId) {
        
        data_file.seekg(0, ios::beg);  // Rewind the data_file to the beginning for reading

        // TO_DO: Read pages from your data file (using read_from_data_file) and search for the employee ID in those pages. Be mindful of the page limit in main memory.        
        int page_number = 0;
        while (buffer[page_number].read_from_data_file(data_file)) {
            for (auto& record : buffer[page_number].records) {
                if (record.id == searchId) {
                    record.print();
                    return;
                }
            }
            page_number = (page_number + 1) % buffer.size();
        }
        // TO_DO: Print "Record not found" if no records match.
        cout << "Record not found" << endl;

    }
};
