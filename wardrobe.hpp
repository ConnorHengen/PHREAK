struct Outfit {
  unsigned short owned[5] = {1, 1, 1, 1, 1};
  // Use the former alignment padding to preserve existing save offsets.
  unsigned short lenses=0;
  int eyewear() const {
    if(worn[0]==0 || worn[0]==1)return worn[0];
    return lenses>=1 && lenses<=2 && has(0,lenses-1) ? lenses-1 : -1;
  }
  int selected(int row,int cell) const {
    return row==0 && cell<2 ? eyewear() : worn[row];
  }
  void remove(int row,int cell){
    if(row==0 && cell<2){
      lenses=0;
      if(worn[0]<2)worn[0]=-1;
    }else worn[row]=-1;
  }
  int worn[5]{-1,-1,-1,-1,-1};
  unsigned guns = 1;
  bool has(int row, int i) const {
    return i >= 0 && i < 12 && (owned[row] & (1u << i));
  }
  bool wear(int row, int i) {
    if (!has(row, i))
      return false;
    if(row==0){
      int glass=eyewear();
      lenses=glass+1;
      if(worn[0]<2)worn[0]=-1;
      if(i<2){ lenses=i+1; return true; }
    }
    worn[row] = i;
    return true;
  }
};
constexpr const char *slotName[] = {"HEADWEAR", "TOP", "BOTTOMS", "BOOTS",
                                    "BACKPACK"};
constexpr const char *garment[][12] = {
    {"SPORT SHADES", "ICE GOGGLES", "NORDIC KNIT", "RED KNIT", "ASH BEANIE",
     "VIOLET WRAP", "RACE SCARF", "EAR DEFENDERS", "HEADBAND", "HEADLAMP",
     "STORM HOOD", "NECK WARMER"},
    {"GLACIER PUFFER", "BLUE GORE-TEX", "CRIMSON PARKA", "FOG JACKET",
     "IRIS FLEECE", "RESCUE COAT", "SUMMIT PUFFER", "FJORD SHELL",
     "PINE FLEECE", "SHALE PUFFER", "WHITEOUT", "FUR PARKA"},
    {"GRAPHITE PANTS", "SURF CARGOS", "BLUE PADS", "RED DESCENT", "SLATE SHELL",
     "VIOLET CARGOS", "EMBER PANTS", "PATROL BIB", "OCEAN CARGOS",
     "FOREST GUARD", "STORM PANTS", "ALPINE WHITE"},
    {"TRAIL BOOTS", "ICE RUNNERS", "RIDGE BOOTS", "RED GAITERS", "GREY ASCENT",
     "PURPLE TREK", "RESCUE BOOTS", "SUMMIT BOOTS", "NAVY GAITERS", "FERN HIGH",
     "SHALE WALKER", "FROST BOOTS"},
    {"DAY PACK", "ROPE BAG", "RIDGE PACK", "WHITE HAULER", "NIGHT PACK",
     "TURQUOISE KIT", "BLUE ASCENT", "PATROL PACK", "SLATE PACK", "IRIS CAMP",
     "FLARE PACK", "SUMMIT KIT"}};
