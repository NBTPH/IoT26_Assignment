#ifndef _CIOT_DATAKEY_H_
#define _CIOT_DATAKEY_H_

#include <functional>
#include <string>

enum class CIOT_DataKeyType {
    NONE,
    BOOL,
    INT,
    UNSIGNED_INT,
    FLOAT,
    DOUBLE,
    STRING
};

enum class CIOT_PublishTarget {
    NONE,
    ATTRIBUTES, //used for keys that's going to be controlled by the platform 
    TELEMETRY,  //used for simply sending data to be monitored
    BOTH        //used for both monitoring and control widgets
};

class CIOT_DataKeyBase {
protected:
    std::string name;
    bool dirty;
    CIOT_DataKeyType type;
    CIOT_PublishTarget publish_topics;

    explicit CIOT_DataKeyBase(const std::string& name_input);

public:
    virtual ~CIOT_DataKeyBase() = default;

    const std::string& get_name() const;
    CIOT_DataKeyType get_type() const;
    CIOT_PublishTarget get_publish_topics() const;
    void set_publish_topics(CIOT_PublishTarget input_publish_topics = CIOT_PublishTarget::TELEMETRY);
    bool is_dirty() const;
    void set_dirty(bool set);

    virtual std::string to_str() const = 0;

    // The derived key overrides these overloads and performs conversion
    // into its stored type.
    virtual bool write(bool input_data);
    virtual bool write(int input_data);
    virtual bool write(unsigned int input_data);
    virtual bool write(float input_data);
    virtual bool write(double input_data);
    virtual bool write(const std::string& input_data);

    // Reads use output parameters because C++ cannot overload by return type.
    virtual bool read(bool& output_data) const;
    virtual bool read(int& output_data) const;
    virtual bool read(unsigned int& output_data) const;
    virtual bool read(float& output_data) const;
    virtual bool read(double& output_data) const;
    virtual bool read(std::string& output_data) const;
};

template <typename T>
class CIOT_DataKey : public CIOT_DataKeyBase {
private:
    T data{};

    std::function<void(const T&)> change_callback;

    bool assign_value(const T input_data);

    template <typename U>
    bool write_converted(U input_data);

    template <typename U>
    bool read_converted(U& output_data) const;

public:
    explicit CIOT_DataKey(
        const std::string& name_input,
        const T& initial_value = T{},
        std::function<void(const T&)> input_change_callback = nullptr,
        CIOT_PublishTarget input_publish_topics = CIOT_PublishTarget::TELEMETRY
    );

    using CIOT_DataKeyBase::write;
    using CIOT_DataKeyBase::read;

    bool write(bool input_data) override;
    bool write(int input_data) override;
    bool write(unsigned int input_data) override;
    bool write(float input_data) override;
    bool write(double input_data) override;
    bool write(const std::string& input_data) override;

    bool read(bool& output_data) const override;
    bool read(int& output_data) const override;
    bool read(unsigned int& output_data) const override;
    bool read(float& output_data) const override;
    bool read(double& output_data) const override;
    bool read(std::string& output_data) const override;

    T read() const;

    std::string to_str() const override;
};

extern template class CIOT_DataKey<bool>;
extern template class CIOT_DataKey<int>;
extern template class CIOT_DataKey<unsigned int>;
extern template class CIOT_DataKey<float>;
extern template class CIOT_DataKey<double>;
extern template class CIOT_DataKey<std::string>;

#endif
