#ifndef NODE_PYBIND_CONVERTERS_HPP
#define NODE_PYBIND_CONVERTERS_HPP

#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "array/array.hpp"
#include "array/array_numpy_bridge.hpp"
#include "node/node.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
namespace py = pybind11;

std::shared_ptr<Data> stringAsS1Data(const std::string& value) {
    py::module_ numpy = py::module_::import("numpy");
    py::array array = numpy.attr("frombuffer")(
        py::bytes(value), numpy.attr("dtype")("S1")).cast<py::array>();
    return std::make_shared<Array>(arraybridge::arrayFromPyArray(array));
}

std::string joinedStringSequence(const py::handle& value, bool& isStringSequence) {
    isStringSequence = false;
    if (!py::isinstance<py::list>(value) && !py::isinstance<py::tuple>(value)) {
        return {};
    }

    py::sequence sequence = py::reinterpret_borrow<py::sequence>(value);
    const size_t size = py::len(sequence);
    if (size == 0) {
        return {};
    }

    std::string joined;
    for (size_t index = 0; index < size; ++index) {
        py::object item = py::reinterpret_borrow<py::object>(sequence[index]);
        if (!py::isinstance<py::str>(item)) {
            return {};
        }
        if (index != 0) {
            joined.push_back(' ');
        }
        joined += item.cast<std::string>();
    }
    isStringSequence = true;
    return joined;
}

std::shared_ptr<Data> dataFromPyObject(
    const py::object& data,
    const char* context,
    bool storeStringsAsS1 = true) {
    if (data.is_none()) {
        return std::make_shared<Array>();
    }

    if (storeStringsAsS1 && py::isinstance<py::str>(data)) {
        return stringAsS1Data(data.cast<std::string>());
    }

    if (storeStringsAsS1 && py::isinstance<Array>(data)) {
        const auto array = data.cast<std::shared_ptr<Array>>();
        if (array && array->hasString()) {
            return stringAsS1Data(array->extractString());
        }
    }

    if (py::isinstance<Data>(data)) {
        return data.cast<std::shared_ptr<Data>>();
    }

    if (py::isinstance<py::str>(data)) {
        return std::make_shared<Array>(data.cast<std::string>(), false);
    }

    // bool before int because bool is an int subclass in Python
    if (py::isinstance<py::bool_>(data)) {
        return std::make_shared<Array>(data.cast<bool>());
    }

    if (py::isinstance<py::int_>(data)) {
        return std::make_shared<Array>(data.cast<int64_t>());
    }

    if (py::isinstance<py::float_>(data)) {
        return std::make_shared<Array>(data.cast<double>());
    }

    if (py::isinstance<py::array>(data)) {
        if (storeStringsAsS1) {
            py::array arrayData = data.cast<py::array>();
            const std::string kind = py::str(arrayData.dtype().attr("kind")).cast<std::string>();
            if (kind == "S" || kind == "U") {
                py::object textArray = arrayData.attr("astype")("str").attr("ravel")("C");
                py::object joined = py::str(" ").attr("join")(textArray);
                return stringAsS1Data(joined.cast<std::string>());
            }
        }
        return std::make_shared<Array>(arraybridge::arrayFromPyArray(data.cast<py::array>()));
    }

    if (py::isinstance<py::list>(data) || py::isinstance<py::tuple>(data)) {
        if (storeStringsAsS1) {
            bool isStringSequence = false;
            const std::string joined = joinedStringSequence(data, isStringSequence);
            if (isStringSequence) {
                return stringAsS1Data(joined);
            }
        }
        try {
            py::module_ np = py::module_::import("numpy");
            py::array arrayData = np.attr("asarray")(data).cast<py::array>();
            if (storeStringsAsS1) {
                const std::string kind = py::str(arrayData.dtype().attr("kind")).cast<std::string>();
                if (kind == "S" || kind == "U") {
                    py::object textArray = arrayData.attr("astype")("str").attr("ravel")("C");
                    py::object joined = py::str(" ").attr("join")(textArray);
                    return stringAsS1Data(joined.cast<std::string>());
                }
            }
            return std::make_shared<Array>(arraybridge::arrayFromPyArray(arrayData));
        } catch (const py::error_already_set&) {
            throw py::type_error(
                std::string(context) + ": list/tuple could not be converted to a NumPy array");
        }
    }

    // NumPy scalars (and 0d/size-1 arrays) can often be converted through item()
    if (py::hasattr(data, "item")) {
        try {
            py::object scalar = data.attr("item")();
            if (scalar.ptr() != data.ptr()) {
                return dataFromPyObject(scalar, context, storeStringsAsS1);
            }
        } catch (const py::error_already_set&) {
            // Fall through to final type error.
        }
    }

    throw py::type_error(
        std::string(context) +
        ": unsupported data type: " + py::str(py::type::of(data)).cast<std::string>());
}

py::object interpretData(const std::shared_ptr<Data>& data, const py::object& splitStringsLogic);

ParameterValue parameterValueFromPyObject(
    const py::handle& value,
    const char* context,
    bool storeStringsAsS1 = true) {
    py::object objectValue = py::reinterpret_borrow<py::object>(value);

    if (objectValue.is_none() || PyCallable_Check(objectValue.ptr())) {
        return ParameterValue::makeNull();
    }

    if (py::isinstance<Node>(objectValue)) {
        return ParameterValue::makeNull();
    }

    if (py::isinstance<py::dict>(objectValue)) {
        ParameterValue::DictEntries entries;
        py::dict mapping = objectValue.cast<py::dict>();
        entries.reserve(mapping.size());
        for (const auto& item : mapping) {
            if (!py::isinstance<py::str>(item.first)) {
                throw py::type_error(std::string(context) + ": parameter names must be strings");
            }
            entries.emplace_back(
                item.first.cast<std::string>(),
                parameterValueFromPyObject(item.second, context, storeStringsAsS1));
        }
        return ParameterValue::makeDict(std::move(entries));
    }

    if (py::isinstance<py::list>(objectValue) || py::isinstance<py::tuple>(objectValue)) {
        py::sequence sequenceValue = objectValue.cast<py::sequence>();
        const size_t sequenceSize = py::len(sequenceValue);
        if (sequenceSize == 0) {
            return ParameterValue::makeNull();
        }

        py::object firstElement = py::reinterpret_borrow<py::object>(sequenceValue[0]);
        if (firstElement.is_none() || py::isinstance<Node>(firstElement)) {
            return ParameterValue::makeNull();
        }

        if (py::isinstance<py::dict>(firstElement)) {
            ParameterValue::ListEntries entries;
            entries.reserve(sequenceSize);
            for (size_t i = 0; i < sequenceSize; ++i) {
                py::object item = py::reinterpret_borrow<py::object>(sequenceValue[i]);
                if (!py::isinstance<py::dict>(item)) {
                    throw py::value_error(std::string(context) + ": expected dict in list of dicts");
                }
                entries.push_back(parameterValueFromPyObject(item, context, storeStringsAsS1));
            }
            return ParameterValue::makeList(std::move(entries));
        }
    }

    return ParameterValue::makeData(dataFromPyObject(objectValue, context, storeStringsAsS1));
}

py::object pyObjectFromParameterValue(
    const ParameterValue& value,
    bool transformNumpyScalars,
    const py::object& splitStringsLogic = py::none()) {
    switch (value.kind) {
        case ParameterValue::Kind::Null:
            return py::none();

        case ParameterValue::Kind::Data: {
            if (!value.data || value.data->isNone()) {
                return py::none();
            }

            if (!splitStringsLogic.is_none() && value.data->hasString()) {
                return interpretData(value.data, splitStringsLogic);
            }

            auto arrayData = std::dynamic_pointer_cast<Array>(value.data);
            if (!arrayData) {
                return py::cast(value.data);
            }

            py::array output = arraybridge::toPyArray(*arrayData);
            if (transformNumpyScalars && output.size() == 1) {
                try {
                    return output.attr("item")();
                } catch (const py::error_already_set&) {
                    // Keep array output when item() is not applicable.
                }
            }
            return output;
        }

        case ParameterValue::Kind::Dict: {
            py::dict output;
            for (const auto& [key, childValue] : value.dictEntries) {
                output[py::str(key)] = pyObjectFromParameterValue(
                    childValue, transformNumpyScalars, splitStringsLogic);
            }
            return output;
        }

        case ParameterValue::Kind::List: {
            py::list output;
            for (const auto& childValue : value.listEntries) {
                output.append(pyObjectFromParameterValue(
                    childValue, transformNumpyScalars, splitStringsLogic));
            }
            return output;
        }
    }

    throw py::value_error("get_parameters: unsupported ParameterValue kind");
}

std::string trimString(std::string value) {
    auto isNotSpace = [](unsigned char c) {
        return !std::isspace(c);
    };

    value.erase(std::remove(value.begin(), value.end(), '\0'), value.end());
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), isNotSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), isNotSpace).base(), value.end());
    return value;
}

std::vector<std::string> splitString(const std::string& value, const char delimiter) {
    std::vector<std::string> output;
    std::string item;

    for (const char c : value) {
        if (c == delimiter) {
            item = trimString(item);
            if (!item.empty()) {
                output.push_back(item);
            }
            item.clear();
        } else {
            item.push_back(c);
        }
    }

    item = trimString(item);
    if (!item.empty()) {
        output.push_back(item);
    }
    return output;
}

py::object pyObjectFromStringList(const std::vector<std::string>& values) {
    if (values.size() == 1) {
        return py::str(values.front());
    }

    py::list output;
    for (const auto& value : values) {
        output.append(py::str(value));
    }
    return output;
}

py::array pyArrayFromData(const std::shared_ptr<Data>& data, const char* context) {
    auto arrayData = std::dynamic_pointer_cast<Array>(data);
    if (!arrayData) {
        throw py::type_error(std::string(context) + " is only available for Array-backed data");
    }
    return arraybridge::toPyArray(*arrayData);
}

std::string stringFromStringArrayObject(const py::object& object, bool characterItems) {
    py::module_ np = py::module_::import("numpy");
    py::object stringArray = np.attr("asarray")(object).attr("astype")("str");
    py::list values = stringArray.attr("ravel")(py::arg("order") = "K").attr("tolist")();

    std::string output;
    const std::string separator = characterItems ? std::string("") : std::string(" ");
    for (const auto& item : values) {
        std::string value = trimString(py::str(item).cast<std::string>());
        if (value.empty()) {
            continue;
        }
        if (!output.empty() && !separator.empty()) {
            output += separator;
        }
        output += value;
    }
    return trimString(output);
}

std::vector<std::string> stringsFromRows(const Array& arrayData) {
    py::array pyArray = arraybridge::toPyArray(arrayData);
    const std::string dtypeKind = py::str(pyArray.attr("dtype").attr("kind")).cast<std::string>();
    const size_t itemSize = pyArray.attr("dtype").attr("itemsize").cast<size_t>();
    const bool characterItems =
        (dtypeKind == "S" && itemSize == sizeof(char)) ||
        (dtypeKind == "U" && itemSize == sizeof(char32_t));

    if (pyArray.ndim() == 0) {
        return {stringFromStringArrayObject(pyArray, characterItems)};
    }

    if (pyArray.ndim() == 1 && characterItems) {
        return {stringFromStringArrayObject(pyArray, characterItems)};
    }

    // For multi-dimensional F-contiguous character arrays (e.g. CGNS C1 data
    // stored as shape (M,N) F-contiguous where each column is a string), iterate
    // columns instead of rows. Transpose so that rows of the view correspond to
    // CGNS strings (columns in the F-contiguous original).
    const bool iterateColumns =
        characterItems && pyArray.ndim() >= 2 &&
        (pyArray.flags() & 0x0002) != 0;  // NPY_ARRAY_F_CONTIGUOUS

    py::array arrayToIterate = iterateColumns ? pyArray.attr("T").cast<py::array>() : pyArray;

    std::vector<std::string> output;
    const auto numberOfRows = static_cast<size_t>(arrayToIterate.shape(0));
    output.reserve(numberOfRows);
    for (size_t i = 0; i < numberOfRows; ++i) {
        py::object row = arrayToIterate.attr("__getitem__")(py::int_(i));
        std::string value = stringFromStringArrayObject(row, characterItems);
        if (!value.empty()) {
            output.push_back(value);
        }
    }

    if (output.empty()) {
        output.push_back(std::string(""));
    }
    return output;
}

py::object interpretData(const std::shared_ptr<Data>& data, const py::object& splitStringsLogic) {
    if (!data || data->isNone()) {
        return py::none();
    }

    if (!data->hasString()) {
        return pyArrayFromData(data, "interpret_data");
    }

    if (splitStringsLogic.is_none()) {
        return py::str(data->extractString());
    }

    const std::string logic = py::str(splitStringsLogic).cast<std::string>();
    if (logic == "spaces") {
        return pyObjectFromStringList(splitString(data->extractString(), ' '));
    }
    if (logic == "eol") {
        return pyObjectFromStringList(splitString(data->extractString(), '\n'));
    }

    auto arrayData = std::dynamic_pointer_cast<Array>(data);
    if (!arrayData) {
        throw py::type_error("interpret_data row splitting is only available for Array-backed data");
    }

    if (logic == "rows") {
        return pyObjectFromStringList(stringsFromRows(*arrayData));
    }
    if (logic == "rows_then_spaces") {
        std::vector<std::string> output;
        for (const auto& row : stringsFromRows(*arrayData)) {
            auto rowWords = splitString(row, ' ');
            output.insert(output.end(), rowWords.begin(), rowWords.end());
        }
        return pyObjectFromStringList(output);
    }

    throw py::value_error(
        "interpret_data: split_strings_logic must be 'spaces', 'rows', "
        "'rows_then_spaces', 'eol' or None");
}

py::object interpretNodeData(const Node& node, const py::object& splitStringsLogic) {
    return interpretData(node.dataPtr(), splitStringsLogic);
}

} // namespace


#endif // NODE_PYBIND_CONVERTERS_HPP
