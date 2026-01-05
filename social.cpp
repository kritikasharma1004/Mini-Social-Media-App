#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <ctime>
#include <algorithm>
using namespace std;

// -------------------- Helpers --------------------
using uid_t = unsigned long long;
static uid_t next_uid = 1;

enum class Privacy { Public, FriendsOnly, Private };

string to_string(Privacy p) {
    switch(p) {
        case Privacy::Public: return "Public";
        case Privacy::FriendsOnly: return "FriendsOnly";
        case Privacy::Private: return "Private";
    }
    return "Unknown";
}

// -------------------- Post hierarchy (polymorphism) --------------------
class Post {
public:
    uid_t id;
    uid_t author_id;
    time_t timestamp;
    Privacy privacy;

    Post(uid_t author, Privacy p = Privacy::Public)
        : id(next_uid++), author_id(author), timestamp(time(nullptr)), privacy(p) {}

    virtual ~Post() {}

    virtual void display() const = 0;
};

class TextPost : public Post {
public:
    string text;
    TextPost(uid_t author, const string &t, Privacy p = Privacy::Public)
        : Post(author, p), text(t) {}

    void display() const override {
        cout << "[TextPost id=" << id << "] author=" << author_id << " time=" << ctime(&timestamp);
        cout << "    " << text << "\n";
        cout << "    Privacy: " << to_string(privacy) << "\n";
    }
};

class ImagePost : public Post {
public:
    string image_path;
    string caption;
    ImagePost(uid_t author, const string &path, const string &cap = "", Privacy p = Privacy::Public)
        : Post(author, p), image_path(path), caption(cap) {}

    void display() const override {
        cout << "[ImagePost id=" << id << "] author=" << author_id << " time=" << ctime(&timestamp);
        cout << "    Image: " << image_path << "\n";
        if (!caption.empty()) cout << "    Caption: " << caption << "\n";
        cout << "    Privacy: " << to_string(privacy) << "\n";
    }
};

// -------------------- Message / Chat (simulated) --------------------
struct Message {
    uid_t from;
    string text;
    time_t time_sent;
    Message(uid_t f, const string &t) : from(f), text(t), time_sent(time(nullptr)) {}
};

class ChatRoom {
public:
    uid_t id;
    vector<uid_t> participants;
    vector<Message> messages;

    ChatRoom(const vector<uid_t> &p) : id(next_uid++), participants(p) {}

    void post_message(uid_t from, const string &txt) {
        messages.emplace_back(from, txt);
    }

    void show_history() const {
        cout << "-- ChatRoom " << id << " history --\n";
        for (const auto &m : messages) {
            cout << "(" << m.from << ") " << ctime(&m.time_sent) << "   " << m.text << "\n";
        }
    }
};

// -------------------- User --------------------
class User {
public:
    uid_t id;
    string username;
    string full_name;
    Privacy default_privacy;

    vector<Post*> posts;
    vector<uid_t> friends;

    User(const string &uname, const string &fname, Privacy p = Privacy::Public)
        : id(next_uid++), username(uname), full_name(fname), default_privacy(p) {
        cout << "User constructed: " << username << " (id=" << id << ")\n";
    }

    ~User() {
        cout << "Deleting user: " << username << " (id=" << id << ")\n";
        for (auto post : posts) delete post;
    }

    void add_post(Post *p) {
        if (p) posts.push_back(p);
    }

    void remove_post(uid_t post_id) {
        auto it = std::find_if(posts.begin(), posts.end(),
            [post_id](Post* p) { return p && p->id == post_id; });
        if (it != posts.end()) {
            delete *it;
            posts.erase(it);
        }
    }

    void show_posts(uid_t viewer_id) const {
        cout << "--- Posts of " << username << " ---\n";
        for (auto post : posts) {
            if (!post) continue;
            if (post->privacy == Privacy::Public) {
                post->display();
            } else if (post->privacy == Privacy::FriendsOnly) {
                if (is_friend(viewer_id) || viewer_id == id) post->display();
            } else {
                if (viewer_id == id) post->display();
            }
        }
    }

    void befriend(uid_t other) {
        if (!is_friend(other)) friends.push_back(other);
    }

    bool is_friend(uid_t other) const {
        return std::find(friends.begin(), friends.end(), other) != friends.end();
    }
};

// -------------------- SocialNetwork manager --------------------
class SocialNetwork {
public:
    unordered_map<uid_t, User*> users;
    vector<ChatRoom*> chats;

    ~SocialNetwork() {
        for (auto c : chats) delete c;
        for (auto &kv : users) delete kv.second;
    }

    User* create_user(const string &uname, const string &fullname, Privacy p = Privacy::Public) {
        User *u = new User(uname, fullname, p);
        users[u->id] = u;
        return u;
    }

    void delete_user(uid_t id) {
        auto it = users.find(id);
        if (it == users.end()) return;
        delete it->second;
        users.erase(it);
    }

    ChatRoom* create_chat(const vector<uid_t> &participants) {
        ChatRoom *c = new ChatRoom(participants);
        chats.push_back(c);
        return c;
    }

    User* find_user(uid_t id) {
        auto it = users.find(id);
        return (it == users.end()) ? nullptr : it->second;
    }
};


void show_menu() {
    cout << "\n--- Social Network Menu ---\n";
    cout << "1. Create user\n";
    cout << "2. Login\n";
    cout << "3. Exit\n";
    cout << "Choose option: ";
}

void user_menu() {
    cout << "\n--- User Menu ---\n";
    cout << "1. Add friend\n";
    cout << "2. Create text post\n";
    cout << "3. Create image post\n";
    cout << "4. View my posts\n";
    cout << "5. View another user's posts\n";
    cout << "6. Start chat\n";
    cout << "7. Logout\n";
    cout << "Choose option: ";
}

Privacy ask_privacy() {
    int p;
    cout << "Select privacy (0: Public, 1: FriendsOnly, 2: Private): ";
    cin >> p;
    cin.ignore();
    switch (p) {
        case 0: return Privacy::Public;
        case 1: return Privacy::FriendsOnly;
        case 2: return Privacy::Private;
        default: return Privacy::Public;
    }
}

int main() {
    SocialNetwork network;
    unordered_map<string, uid_t> username_to_id;
    int main_choice;
    bool running = true;

    while (running) {
        show_menu();
        cin >> main_choice;
        cin.ignore();

        if (main_choice == 1) {
            string uname, fname;
            cout << "Enter username: ";
            getline(cin, uname);
            cout << "Enter full name: ";
            getline(cin, fname);
            Privacy priv = ask_privacy();
            User* u = network.create_user(uname, fname, priv);
            username_to_id[uname] = u->id;
            cout << "User created! Your user ID: " << u->id << endl;
        }
        else if (main_choice == 2) {
            string uname;
            cout << "Enter username to login: ";
            getline(cin, uname);
            if (username_to_id.find(uname) == username_to_id.end()) {
                cout << "User not found.\n";
                continue;
            }
            uid_t uid = username_to_id[uname];
            User* user = network.find_user(uid);
            if (!user) {
                cout << "User not found.\n";
                continue;
            }
            bool logged_in = true;
            while (logged_in) {
                user_menu();
                int uchoice;
                cin >> uchoice;
                cin.ignore();
                if (uchoice == 1) {
                    string friend_uname;
                    cout << "Enter friend's username: ";
                    getline(cin, friend_uname);
                    if (username_to_id.find(friend_uname) != username_to_id.end()) {
                        user->befriend(username_to_id[friend_uname]);
                        cout << "Friend added!\n";
                    } else {
                        cout << "Friend not found.\n";
                    }
                }
                else if (uchoice == 2) {
                    string text;
                    cout << "Enter post text: ";
                    getline(cin, text);
                    Privacy priv = ask_privacy();
                    user->add_post(new TextPost(user->id, text, priv));
                    cout << "Text post added!\n";
                }
                else if (uchoice == 3) {
                    string img, cap;
                    cout << "Enter image path: ";
                    getline(cin, img);
                    cout << "Enter caption: ";
                    getline(cin, cap);
                    Privacy priv = ask_privacy();
                    user->add_post(new ImagePost(user->id, img, cap, priv));
                    cout << "Image post added!\n";
                }
                else if (uchoice == 4) {
                    user->show_posts(user->id);
                }
                else if (uchoice == 5) {
                    string other_uname;
                    cout << "Enter username to view: ";
                    getline(cin, other_uname);
                    if (username_to_id.find(other_uname) != username_to_id.end()) {
                        User* other = network.find_user(username_to_id[other_uname]);
                        if (other) other->show_posts(user->id);
                        else cout << "User not found.\n";
                    } else {
                        cout << "User not found.\n";
                    }
                }
                else if (uchoice == 6) {
                    string chat_uname;
                    cout << "Enter username to chat with: ";
                    getline(cin, chat_uname);
                    if (username_to_id.find(chat_uname) != username_to_id.end()) {
                        uid_t other_id = username_to_id[chat_uname];
                        ChatRoom* chat = network.create_chat({user->id, other_id});
                        cout << "Chat started. Type messages (type 'exit' to end chat):\n";
                        string msg;
                        while (true) {
                            cout << "You: ";
                            getline(cin, msg);
                            if (msg == "exit") break;
                            chat->post_message(user->id, msg);
                        }
                        chat->show_history();
                    } else {
                        cout << "User not found.\n";
                    }
                }
                else if (uchoice == 7) {
                    logged_in = false;
                }
                else {
                    cout << "Invalid option.\n";
                }
            }
        }
        else if (main_choice == 3) {
            running = false;
        }
        else {
            cout << "Invalid option.\n";
        }
    }
    cout << "Exiting Social Network...\n";
    return 0;
}
// ...existing code...