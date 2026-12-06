#include <CIOT_DataKey.h>
#include <type_traits>
#include <sstream>



namespace {

template <typename To>
bool string_to_value(const std::string& input, To& output) {
    std::istringstream stream(input);
    stream >> output;
    stream >> std::ws;
    return !stream.fail() && stream.eof();
}

bool string_to_value(const std::string& input, bool& output) {
    if (input == "true") {
        output = true;
        return true;
    }
    if (input == "false") {
        output = false;
        return true;
    }
    return false;
}

template <typename To, typename From>
bool convert_value(const From& input, To& output) {
    output = static_cast<To>(input);
    return true;
}

template <typename To>
bool convert_value(const std::string& input, To& output) {
    return string_to_value(input, output);
}

template <typename From>
bool convert_value(const From& input, std::string& output) {
    std::ostringstream stream;
    stream << std::boolalpha << input;
    output = stream.str();
    return true;
}

bool convert_value(const std::string& input, std::string& output) {
    output = input;
    return true;
}

} // namespace

CIOT_DataKeyBase::CIOT_DataKeyBase(const std::string& name_input)
    : name(name_input), dirty(false), type(CIOT_DataKeyType::NONE) {}

const std::string& CIOT_DataKeyBase::get_name() const {
    return name;
}

CIOT_DataKeyType CIOT_DataKeyBase::get_type() const {
    return type;
}

CIOT_PublishTarget CIOT_DataKeyBase::get_publish_topics() const {
    return publish_topics;
}

void CIOT_DataKeyBase::set_publish_topics(CIOT_PublishTarget input_publish_topics){
    publish_topics = input_publish_topics;
}

bool CIOT_DataKeyBase::is_dirty() const {
    return dirty;
}

void CIOT_DataKeyBase::set_dirty(bool set) {
    dirty = set;
}

bool CIOT_DataKeyBase::write(bool) {
    return false;
}

bool CIOT_DataKeyBase::write(int) {
    return false;
}

bool CIOT_DataKeyBase::write(unsigned int) {
    return false;
}

bool CIOT_DataKeyBase::write(float) {
    return false;
}

bool CIOT_DataKeyBase::write(double) {
    return false;
}

bool CIOT_DataKeyBase::write(const std::string&) {
    return false;
}

bool CIOT_DataKeyBase::read(bool&) const {
    return false;
}

bool CIOT_DataKeyBase::read(int&) const {
    return false;
}

bool CIOT_DataKeyBase::read(unsigned int&) const {
    return false;
}

bool CIOT_DataKeyBase::read(float&) const {
    return false;
}

bool CIOT_DataKeyBase::read(double&) const {
    return false;
}

bool CIOT_DataKeyBase::read(std::string&) const {
    return false;
}

template <typename T>
CIOT_DataKey<T>::CIOT_DataKey(
    const std::string& name_input,
    const T& initial_value,
    std::function<void(const T&)> input_change_callback,
    CIOT_PublishTarget input_publish_topics
) : CIOT_DataKeyBase(name_input), data(initial_value), change_callback(input_change_callback) {
    
    publish_topics = input_publish_topics;
    
    if (std::is_same<T, bool>::value) {
        type = CIOT_DataKeyType::BOOL;
    } else if (std::is_same<T, int>::value) {
        type = CIOT_DataKeyType::INT;
    } else if (std::is_same<T, unsigned int>::value) {
        type = CIOT_DataKeyType::UNSIGNED_INT;
    } else if (std::is_same<T, float>::value) {
        type = CIOT_DataKeyType::FLOAT;
    } else if (std::is_same<T, double>::value) {
        type = CIOT_DataKeyType::DOUBLE;
    } else if (std::is_same<T, std::string>::value) {
        type = CIOT_DataKeyType::STRING;
    } else {
        type = CIOT_DataKeyType::NONE;
    }

}

template <typename T>
bool CIOT_DataKey<T>::assign_value(const T input_data) {
    if (data == input_data) {
        return false;
    }

    data = input_data;
    dirty = true;

    if (change_callback){
        change_callback(data);
    }

    return true;
}

template <typename T>
template <typename U>
bool CIOT_DataKey<T>::write_converted(U input_data) {
    T converted{};
    if (!convert_value(input_data, converted)) {
        return false;
    }
    return assign_value(converted);
}

template <typename T>
template <typename U>
bool CIOT_DataKey<T>::read_converted(U& output_data) const {
    return convert_value(data, output_data);
}

template <typename T>
bool CIOT_DataKey<T>::write(bool input_data) {
    return write_converted(input_data);
}

template <typename T>
bool CIOT_DataKey<T>::write(int input_data) {
    return write_converted(input_data);
}

template <typename T>
bool CIOT_DataKey<T>::write(unsigned int input_data) {
    return write_converted(input_data);
}

template <typename T>
bool CIOT_DataKey<T>::write(float input_data) {
    return write_converted(input_data);
}

template <typename T>
bool CIOT_DataKey<T>::write(double input_data) {
    return write_converted(input_data);
}

template <typename T>
bool CIOT_DataKey<T>::write(const std::string& input_data) {
    T converted{};

    if (!convert_value(input_data, converted)) {
        return false;
    }

    if (data == converted) {
        return false;
    }

    data = converted;
    dirty = true;

    if (change_callback){
        change_callback(data);
    }

    return true;
}

template <typename T>
bool CIOT_DataKey<T>::read(bool& output_data) const {
    return read_converted(output_data);
}

template <typename T>
bool CIOT_DataKey<T>::read(int& output_data) const {
    return read_converted(output_data);
}

template <typename T>
bool CIOT_DataKey<T>::read(unsigned int& output_data) const {
    return read_converted(output_data);
}

template <typename T>
bool CIOT_DataKey<T>::read(float& output_data) const {
    return read_converted(output_data);
}

template <typename T>
bool CIOT_DataKey<T>::read(double& output_data) const {
    return read_converted(output_data);
}

template <typename T>
bool CIOT_DataKey<T>::read(std::string& output_data) const {
    return read_converted(output_data);
}

template <typename T>
T CIOT_DataKey<T>::read() const {
    return data;
}

template <typename T>
std::string CIOT_DataKey<T>::to_str() const {
    std::ostringstream output;
    output << std::boolalpha << data;
    return output.str();
}

template class CIOT_DataKey<bool>;
template class CIOT_DataKey<int>;
template class CIOT_DataKey<unsigned int>;
template class CIOT_DataKey<float>;
template class CIOT_DataKey<double>;
template class CIOT_DataKey<std::string>;
