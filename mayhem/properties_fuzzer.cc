// libFuzzer harness: LuxCore Properties text parser (luxrays::Properties::SetFromString), the
// format of .cfg/.scn files and of every property string handed to the luxcore API. After
// parsing, every value is read back through the typed getters (string/number/bool/blob
// conversions) and the set is serialized with ToString() and parsed again.
#include <cstdint>
#include <exception>
#include <string>

#include "luxrays/utils/properties.h"

using namespace luxrays;

template<class T> static void TryGet(const Property &p, unsigned i) {
	try { (void)p.Get<T>(i); } catch (const std::exception &) { }
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	const std::string text(reinterpret_cast<const char *>(data), size);
	try {
		Properties props;
		props.SetFromString(text);
		for (const std::string &name : props.GetAllNames()) {
			const Property p = props.Get(name);
			for (unsigned i = 0; i < p.GetSize(); ++i) {
				TryGet<std::string>(p, i);
				TryGet<double>(p, i);
				TryGet<float>(p, i);
				TryGet<int>(p, i);
				TryGet<unsigned int>(p, i);
				TryGet<unsigned long long>(p, i);
				TryGet<bool>(p, i);
			}
			(void)p.ToString();
		}
		Properties again;
		again.SetFromString(props.ToString());
	} catch (const std::exception &) {
	}
	return 0;
}
