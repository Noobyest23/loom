#ifndef LOOM_ASSET_H
#define LOOM_ASSET_H

#include "../instance.h"

class Asset: public Instance {
    public:

    std::string get_class_name() override { return "Asset"; };

};

#endif