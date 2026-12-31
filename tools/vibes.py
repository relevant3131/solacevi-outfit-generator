#!/usr/bin/env python3
"""What the styles are made of, and which words mean them.   vibes.py OUT.inc"""
import sys, re
from make_items import SLOTS, TAGS, COLORS
# style: (what it's called, tags it wants or avoids, colors it likes, outfits for women, outfits for men, how likely the small things are)
# An outfit is slots to fill, "a|b" one of them, "x?" sometimes; the number is how often it's picked.
S = {}
def style(key, label, tags, colors, women, men, small): S[key] = (label, tags, colors, women, men, small)
def d(s): return {k: float(v) for k, v in (x.split(":") for x in s.split())}

style("beach", "beach", "beach:3 swim:2 summer:2 boho:.7 linen:1 floral:1 sandals:4 tourist:.4 formal:-3 warm:-3 military:-3 leather:-2 camo:-1.5 gym:-1 office:-3 heels:-4 boots:-5 sneakers:-1 denim:.4 latex:-3 shabby:-1.5 goth:-2 hunting:-2 vintage:-.5 biker:-3 golf:-1",
      "teal:.6 orange:.4 white:.5 yellow:.4 blue:.4 pink:.3 beige:.3", "4 bra undies|shorts|skirt shoes; 2 onepiece shorts|skirt shoes; 2 bra shorts shirt shoes; 2 top shorts shoes; 1 dress shoes; 1 bra undies shirt shoes",
      "4 shorts shirt shoes; 2 shorts shoes; 2 top shorts shoes; 1 top shorts shirt shoes", "glasses:.85 hat:.5 neck:.4 bracelet:.4 watch:.1 ears:.2")
style("pool", "pool day", "swim:4 beach:2 summer:1.5 luxe:.3 sandals:4 formal:-3 warm:-4 military:-3 leather:-2 camo:-1.5 gym:-2 boots:-5 heels:-3 sneakers:-3 denim:-1 shabby:-2 goth:-2 hunting:-3 tourist:-.5",
      "", "5 bra undies shoes; 4 onepiece shoes", "5 shorts shoes; 1 shorts shirt shoes", "glasses:.9 hat:.35 neck:.2 ears:.3 bracelet:.2")
style("club", "night out", "club:3 glam:1.5 sexy:1.5 sparkle:1.2 satin:1 latex:.8 mesh:.6 luxe:.6 animal:.5 heels:3 beach:-2 swim:-4 gym:-3 work:-3 hunting:-4 camo:-3 shabby:-3 vintage:-1 tourist:-3 cozy:-3 military:-3 sandals:-2 sneakers:-1.5 plaid:-2 rude:-1.5 team:-3 western:-1.5 golf:-3 racing:-2 costume:-3 denim:-.6 casual:-.4 runner:0 floral:-.4".replace(" runner:0", ""),
      "black:.8 silver:.4 gold:.4 red:.3", "5 dress shoes; 4 top skirt shoes; 3 top pants shoes; 2 top leggings shoes; 2 bra skirt shoes; 2 onepiece pants shoes; 1 bra pants jacket shoes; 1 top skirt jacket shoes",
      "5 shirt pants shoes; 2 top pants jacket shoes; 2 shirt pants jacket shoes", "neck:.75 ears:.8 bracelet:.5 watch:.35 ring:.4 glasses:.15")
style("date", "date night", "glam:2 luxe:1.2 satin:1.5 lace:1 sexy:1 cute:.7 club:1 heels:3 office:.3 formal:.7 flats:1 swim:-4 beach:-2 gym:-4 work:-3 hunting:-4 camo:-4 shabby:-4 tourist:-4 cozy:-2 military:-4 sandals:-1 sneakers:-1.5 team:-4 rude:-4 costume:-4 loud:-1 racing:-3 punk:-1 latex:-1 hiphop:-1",
      "red:.7 black:.7 white:.2 pink:.3", "6 dress shoes; 2 top skirt shoes; 2 top pants jacket shoes; 1 shirt pants shoes", "4 shirt pants shoes; 3 shirt pants jacket shoes; 1 top pants jacket shoes", "neck:.7 ears:.8 bracelet:.4 watch:.5 ring:.2")
style("luxe", "rich and polished", "luxe:3.5 print:-1.2 satin:1 formal:1 glam:.8 linen:.5 heels:2 flats:1.5 preppy:.6 office:.5 shabby:-5 vintage:-2 work:-3 hunting:-4 camo:-4 tourist:-4 gym:-3 rude:-5 team:-3 military:-4 punk:-2 cozy:-1 sneakers:-.7 loud:-.3 western:-2 costume:-4 swim:-3 beach:-.8 latex:-1.5",
      "white:.6 gold:.8 black:.5 beige:.6", "4 dress shoes; 3 shirt pants shoes; 3 top pants jacket shoes; 2 top skirt jacket shoes", "4 shirt pants shoes; 3 shirt pants jacket shoes; 1 top pants jacket shoes", "neck:.7 ears:.8 bracelet:.5 watch:.95 ring:.4 glasses:.6")
style("formal", "dressed up", "formal:4 luxe:1.5 glam:.8 office:.7 sexy:-.8 satin:.8 heels:3 flats:2.5 plain:.3 sneakers:-6 sandals:-5 boots:-3 casual:-3 shabby:-6 vintage:-3 denim:-5 gym:-6 street:-2 beach:-4 swim:-6 club:-.3 loud:-1.5 hunting:-6 camo:-6 tourist:-6 rude:-6 work:-5 cozy:-4 print:-1 western:-3 team:-6 latex:-5 military:-5 hiphop:-2.5 costume:-5 leather:0 animal:-1 boho:-1 punk:-4 goth:-1.5".replace(" leather:0", ""),
      "black:1 white:.6 navy:.5 silver:.2", "6 dress shoes; 2 shirt pants jacket shoes; 1 shirt skirt shoes", "9 shirt pants jacket shoes; 1 shirt pants shoes", "neck:.7 ears:.9 bracelet:.5 watch:.85")
style("office", "work meeting", "office:4 formal:1 preppy:1 luxe:.6 plain:.6 heels:2 flats:2.5 sexy:-3 club:-3 shabby:-6 vintage:-2 denim:-3 gym:-5 beach:-3 swim:-6 loud:-3 sneakers:-3 sandals:-4 hunting:-6 camo:-6 tourist:-5 rude:-6 cozy:-1.5 street:-1.5 team:-6 military:-5 hiphop:-4 punk:-4 costume:-6 latex:-6 sparkle:-2.5 animal:-1.5 leather:-.4 boots:-1 goth:-2 work:-3 western:-3 print:-1",
      "black:.4 navy:.6 gray:.6 white:.6 beige:.5 blue:.3", "4 shirt pants shoes; 3 shirt skirt shoes; 2 onepiece pants jacket shoes; 2 onepiece skirt jacket shoes; 1 shirt pants jacket shoes", "5 shirt pants shoes; 5 shirt pants jacket shoes; 1 sweat pants shoes", "watch:.9 ears:.6 neck:.35 glasses:0 bracelet:.15")
style("casual", "everyday", "casual:2.5 denim:1 plain:.8 street:.3 cute:.3 sneakers:2 summer:.2 formal:-3 swim:-5 club:-1.5 sexy:-1 shabby:-1.5 rude:-2.5 loud:-1 hunting:-2 camo:-1.5 military:-2 costume:-5 heels:-2 latex:-4 sparkle:-1.5 team:-1 guns:-2.5 gym:-.7 racing:-1",
      "blue:.4 white:.5 gray:.3 black:.3", "4 top pants shoes; 3 top shorts shoes; 2 top pants jacket shoes; 1 sweat pants shoes; 1 hoodie shorts shoes; 1 top skirt shoes", "5 top pants shoes; 3 top shorts shoes; 2 top pants jacket shoes; 2 top pants shirt shoes; 1 hoodie pants shoes", "hat:.35 glasses:.4 watch:.4 neck:.25 ears:.4 bracelet:.2")
style("street", "streetwear", "street:3 hiphop:1.5 skate:.8 print:.4 y2k:.3 sneakers:3 formal:-4 office:-3 swim:-4 beach:-1.5 shabby:-1 tourist:-1.5 western:-2.5 hunting:-2 golf:-3 flats:-2 heels:-2 sandals:-1.5 sleep:-2 costume:-3 guns:-1 plain:.2 club:-.5 rude:-1 work:-.5",
      "black:.8 white:.3 gray:.4", "4 top pants shoes; 3 hoodie pants shoes; 2 top pants jacket shoes; 1 top skirt jacket shoes; 1 hoodie shorts shoes", "4 top pants shoes; 4 hoodie pants shoes; 2 top pants jacket shoes; 1 top shorts shoes", "hat:.65 neck:.5 watch:.3 glasses:.3 ears:.4 phones:.2 ring:.2")
style("hiphop", "hip hop", "hiphop:3.5 street:1.5 loud:.5 team:.8 luxe:.4 y2k:.4 sneakers:3 formal:-4 office:-3 swim:-4 beach:-1.5 shabby:-2.5 vintage:-.8 tourist:-2 western:-3 hunting:-3 golf:-4 flats:-3 heels:-1 sandals:-2 boho:-2 costume:-3 cozy:.2 rude:-1 work:-1.5 punk:-1",
      "black:.6 gold:.8 red:.3 white:.3", "4 top pants shoes; 2 hoodie pants shoes; 2 top pants jacket shoes; 1 bra pants jacket shoes", "4 top pants shoes; 3 hoodie pants shoes; 2 top pants jacket shoes; 2 shirt pants shoes; 1 top shorts shoes", "neck:.95 hat:.7 watch:.7 bracelet:.5 ring:.5 glasses:.45 ears:.4")
style("gym", "gym", "gym:4 plain:.3 sneakers:3 sexy:-.5 formal:-5 swim:-5 beach:-1.5 denim:-5 leather:-4 shabby:-2.5 loud:-1 club:-2 boots:-6 sandals:-5 heels:-6 flats:-5 skate:-2 warm:-1 tourist:-3 rude:-2 hiphop:-1 vintage:-1.5 team:-1.5 costume:-4 office:-4 golf:-1 y2k:-.8 print:-.5",
      "black:.6 gray:.5 pink:.2 teal:.3", "6 bra leggings shoes; 2 bra shorts shoes; 2 top leggings shoes; 1 bra leggings hoodie shoes; 1 coverall shoes", "6 top shorts shoes; 2 top pants shoes; 1 top shorts hoodie shoes", "phones:.45 watch:.4 bracelet:.1 hat:.2")
style("team", "game day", "team:4 hiphop:.5 casual:.5 street:.4 sneakers:3 gym:-.5 formal:-5 swim:-5 boots:-3 sandals:-3 heels:-4 luxe:-2 shabby:-1.5 tourist:-.5 western:-3 hunting:-4 costume:-4 office:-4",
      "", "4 top shorts shoes; 3 top pants shoes; 1 shirt shorts shoes; 1 top skirt shoes", "4 top shorts shoes; 3 top pants shoes; 1 top pants jacket shoes", "hat:.75 neck:.2 watch:.2 ears:.3")
style("biker", "biker", "biker:4 leather:1.5 punk:.8 goth:.3 denim:.6 vintage:.3 boots:4 sneakers:-2 sandals:-6 flats:-4 heels:-1.5 formal:-3 swim:-5 beach:-3 cute:-1.5 preppy:-3 gym:-3 tourist:-4 cozy:-2 floral:-3 sleep:-4 luxe:-1 golf:-5 costume:-4 office:-3 rude:-.5 shabby:-.8 hiphop:-1 plain:.4 tie:0".replace(" tie:0", ""),
      "black:1.3 brown:.4 red:.2", "6 top pants jacket shoes; 1 top shorts jacket shoes; 1 bra pants jacket shoes", "7 top pants jacket shoes", "glasses:.6 bracelet:.5 neck:.3 ears:.3 gloves:.3 ring:.2 hat:.1")
style("western", "western", "western:4.5 cute:-1.5 cozy:-1.5 denim:1.2 leather:.6 plaid:1 boots:2 vintage:.3 sneakers:-4 sandals:-4 flats:-3 heels:-2 formal:-2.5 swim:-5 gym:-4 street:-2 hiphop:-3 club:-1 tourist:-3 beach:-2 latex:-5 office:-2 luxe:-1 team:-3 punk:-1 goth:-2 rude:-1.5 racing:-3 military:-3 hunting:-.5 camo:-1.5 guns:-1 costume:-3 shabby:-.7",
      "brown:.8 blue:.6 beige:.5", "4 shirt pants shoes hat; 3 top pants shoes hat; 2 top shorts shirt shoes hat; 2 top skirt shoes hat; 1 shirt shorts shoes hat; 1 top pants jacket shoes hat", "6 shirt pants shoes hat; 2 top pants shirt shoes hat; 1 shirt pants jacket shoes hat", "bracelet:.5 neck:.3 ears:.3 watch:.2")
style("military", "military", "military:4.5 camo:2 guns:.8 plain:.4 boots:3 work:.3 sneakers:-4 sandals:-6 heels:-6 flats:-5 formal:-4 swim:-6 floral:-4 cute:-3 luxe:-4 glam:-4 beach:-4 tourist:-4 gym:-1.5 street:-.5 hunting:.2 rude:-3 costume:-3 hiphop:-2 sexy:-2 loud:-1",
      "green:1.2 brown:.4 beige:.4 black:.3", "5 top pants shoes; 3 shirt pants shoes; 1 top pants jacket shoes", "4 top pants shoes; 3 shirt pants shoes; 3 top pants jacket shoes", "hat:.75 glasses:.45 watch:.4")
style("hunting", "outdoors", "hunting:4 camo:1.5 work:1 western:.4 boots:3 plaid:.6 denim:.3 sneakers:-2 sandals:-5 heels:-6 flats:-4 formal:-4 swim:-5 club:-4 glam:-5 luxe:-3 street:-1 gym:-1 hiphop:-3 office:-4 beach:-3 cute:-1.5 costume:-3 tourist:-1.5 sexy:-3 floral:-2",
      "green:.8 brown:.7", "4 top pants shoes; 3 shirt pants shoes", "3 top pants shirt shoes; 3 shirt pants vest shoes; 3 top pants vest shoes; 1 top pants shoes", "hat:.85 glasses:.3 watch:.3")
style("fishing", "gone fishing", "fishing:4 hunting:1 summer:1 tourist:.5 beach:.6 casual:.4 camo:.3 sandals:1 boots:.3 sneakers:.5 formal:-5 club:-5 glam:-5 luxe:-3 heels:-6 sexy:-3 gym:-1 hiphop:-3 swim:-2 leather:-2 punk:-3 goth:-3 rude:-1 office:-3 military:-1 costume:-3",
      "blue:.6 green:.4 beige:.3", "4 top shorts shoes; 1 top pants shoes", "5 top shorts shoes; 1 top pants shoes; 1 shirt shorts shoes", "hat:.95 glasses:.8 watch:.2")
style("goth", "goth", "goth:4 cozy:-2 punk:1.5 lace:1.8 latex:1 leather:.8 mesh:1 boots:3 heels:.3 sneakers:-1.5 sandals:-6 flats:-1.5 floral:-1.5 tourist:-6 beach:-5 swim:-5 summer:-1 cute:.2 team:-5 gym:-4 western:-4 hunting:-5 preppy:-1 casual:-.7 golf:-6 camo:-4 loud:-1 rude:-2 racing:-3 denim:-1 costume:-3 hiphop:-1.5 plaid:.2 biker:.5 tourist:-6",
      "black:3.5 purple:.5 red:.4 white:-1 blue:-2 pink:-1.5 yellow:-3 orange:-3 green:-2 beige:-3 teal:-3 brown:-2 gray:-.3 navy:-1 gold:-1.5 silver:.4", "4 top skirt shoes; 3 top pants shoes; 2 dress shoes; 2 top skirt jacket shoes; 1 top leggings jacket shoes", "4 top pants shoes; 3 hoodie pants shoes; 3 top pants jacket shoes; 1 shirt pants shoes", "neck:.95 ears:.7 bracelet:.6 ring:.3 glasses:.2")
style("punk", "punk rock", "punk:4 leather:1.2 goth:1 grunge:1 biker:1 plaid:.4 denim:.6 animal:.4 boots:2.5 sneakers:.5 sandals:-6 flats:-4 heels:-1.5 formal:-3 swim:-5 beach:-4 tourist:-5 preppy:-2 gym:-4 golf:-6 office:-4 luxe:-1.5 cute:-.8 team:-4 floral:-3 hunting:-4 camo:-1 cozy:-1 sleep:-4 western:-1.5 hiphop:-1.5 rude:.2",
      "black:1.8 red:.8 white:.2", "5 top pants jacket shoes; 2 top skirt jacket shoes; 2 top pants shoes", "6 top pants jacket shoes; 2 top pants shoes", "neck:.6 ears:.8 bracelet:.6 ring:.3")
style("grunge", "grunge", "grunge:4 vintage:1.2 plaid:1.5 denim:1 punk:.6 skate:.6 boots:1.5 sneakers:1 sandals:-5 heels:-5 flats:-3 formal:-5 swim:-5 beach:-3 glam:-4 luxe:-4 gym:-3 tourist:-3 club:-3 sparkle:-4 golf:-5 office:-4 team:-2 shabby:.4 hiphop:-1.5 cute:-.5 rude:-1.5 hunting:-2",
      "gray:.5 black:.6 red:.3 green:.2", "5 top pants shirt shoes; 2 top shorts shirt shoes; 1 top pants jacket shoes", "6 top pants shirt shoes; 2 top pants jacket shoes; 1 hoodie pants shoes", "hat:.45 neck:.3 ears:.4 bracelet:.3")
style("vintage", "vintage", "vintage:4 denim:.8 casual:.6 preppy:.3 sneakers:1.2 shabby:-1.5 formal:-1.5 swim:-5 gym:-1 latex:-4 rude:-2 military:-1.5 hunting:-2 costume:-3 guns:-2 heels:-.5 hiphop:-.5 club:-1 street:-.3 team:-.7",
      "brown:.4 orange:.4 yellow:.3 red:.3 beige:.4", "4 top pants shoes; 3 top pants jacket shoes; 1 sweat pants shoes; 1 top shorts shoes", "4 top pants shoes; 3 top pants jacket shoes; 1 sweat pants shoes; 1 shirt pants shoes", "glasses:.6 hat:.3 watch:.4 ears:.4 neck:.2")
style("eighties", "80s neon", "eighties:4 club:.6 loud:.8 gym:.3 tourist:.8 summer:.4 sneakers:2 denim:.3 shabby:-3 formal:-1.5 hunting:-5 camo:-3 military:-4 western:-2 work:-4 goth:-2 grunge:-3 rude:-3 swim:-3 boots:-2 costume:-2 guns:-3 plain:-.3 cozy:-1.5 vintage:-.2",
      "neon:2.2 pink:1.2 teal:1 purple:.6 white:.3", "4 top pants shoes; 3 top shorts jacket shoes; 2 top skirt shoes; 1 coverall jacket shoes", "4 top pants jacket shoes; 3 top shorts shoes; 2 top pants shoes; 1 shirt pants jacket shoes", "glasses:.8 ears:.7 watch:.5 hat:.2 neck:.3 bracelet:.3")
style("y2k", "Y2K", "y2k:4 cute:.8 club:.5 denim:.6 street:.4 sparkle:.5 sneakers:.8 sandals:.2 boots:.4 formal:-3 swim:-4 work:-3 hunting:-5 camo:.2 military:-2 shabby:-2.5 rude:-1.5 tourist:-1.5 western:-1.5 golf:-3 costume:-3 office:-3 flats:-1 beach:-1",
      "pink:.9 blue:.3 silver:.5 purple:.4 white:.2", "4 top pants shoes; 4 top skirt shoes; 1 bra pants jacket shoes; 1 top leggings shoes", "4 top pants shoes; 2 hoodie pants shoes; 2 top pants jacket shoes; 1 top shorts shoes", "glasses:.7 neck:.7 ears:.8 hat:.35 bracelet:.4")
style("boho", "boho", "boho:4 linen:1.2 floral:1 summer:1 knit:.8 beach:.5 cute:.3 sandals:2.5 flats:1 denim:.2 formal:-2 swim:-3 gym:-5 street:-2 hiphop:-4 club:-1 latex:-6 military:-5 camo:-5 hunting:-4 tourist:-3 rude:-5 sneakers:-2.5 heels:-1 team:-6 racing:-6 shabby:-1.5 punk:-3 goth:-2 golf:-4 guns:-6 work:-2",
      "beige:.8 brown:.6 white:.6 orange:.4 green:.3", "4 dress shoes; 3 top skirt shoes; 2 top pants shirt shoes; 2 top shorts shirt shoes; 1 shirt pants shoes", "4 shirt pants shoes; 2 shirt shorts shoes; 2 top pants shirt shoes", "neck:.8 bracelet:.8 ears:.5 hat:.4 glasses:.6 watch:.1")
style("preppy", "preppy", "preppy:4.5 office:.6 golf:.6 plaid:.3 luxe:.3 stripe:.3 cute:.4 flats:2.5 sneakers:.4 shabby:-6 vintage:-.5 formal:-.5 swim:-5 gym:-2 hiphop:-4 club:-2.5 leather:-1.5 boots:-3 heels:-.5 sandals:-3 hunting:-5 camo:-6 tourist:-4 rude:-6 street:-2 military:-5 goth:-3 punk:-5 costume:-5 latex:-6 loud:-2 work:-2 western:-2",
      "navy:1 white:.7 beige:.5 green:.3 red:.2", "4 top skirt jacket shoes; 3 sweat skirt shoes; 2 shirt skirt shoes; 2 shirt pants shoes; 1 sweat shorts shoes", "4 top pants shoes; 3 sweat pants shoes; 2 shirt pants shoes; 2 top shorts shoes; 1 shirt pants jacket shoes", "watch:.7 ears:.5 glasses:.35 hat:.1 neck:.3")
style("golf", "golf", "golf:5 preppy:2.5 plain:.4 summer:.5 sneakers:1.5 gym:-.5 denim:-5 shabby:-6 formal:-2 swim:-5 leather:-1 boots:-6 heels:-6 sandals:-6 hunting:-5 camo:-6 street:-3 hiphop:-5 club:-4 rude:-6 goth:-5 punk:-6 flats:-.5 vintage:-1 costume:-5 military:-5",
      "white:1 navy:.4 green:.5 beige:.4 pink:.2", "4 top skirt shoes; 1 sweat skirt shoes; 1 top shorts shoes", "5 top shorts shoes; 3 top pants shoes; 1 sweat pants shoes", "hat:.95 watch:.6 glasses:.45")
style("skate", "skater", "skate:4 street:1.5 grunge:.6 punk:.4 hiphop:.4 print:.4 sneakers:3 casual:.4 formal:-5 swim:-5 beach:-1.5 office:-4 heels:-6 flats:-4 sandals:-4 boots:-1.5 luxe:-3 glam:-4 tourist:-2 golf:-6 gym:-1.5 western:-3 hunting:-3 shabby:.2 team:-1.5 cute:-.3 rude:-.5 costume:-3",
      "black:.6 white:.3 green:.2", "5 top pants shoes; 2 hoodie pants shoes; 2 top shorts shoes; 1 top pants shirt shoes", "5 top pants shoes; 3 hoodie pants shoes; 2 top shorts shoes; 1 top pants shirt shoes", "hat:.8 neck:.25 ears:.3 watch:.2 phones:.15")
style("racing", "racing", "racing:4.5 biker:.6 loud:.3 street:.4 sneakers:2 boots:.3 vintage:.2 formal:-5 swim:-6 beach:-4 heels:-4 sandals:-6 flats:-4 cute:-1 luxe:-2 hunting:-3 western:-2 gym:-.7 office:-5 tourist:-3 floral:-5 costume:-.8 rude:-2 shabby:-1.5",
      "red:.9 black:.6 white:.5 yellow:.2", "6 top pants jacket shoes; 1 top leggings jacket shoes", "5 top pants jacket shoes; 2 top pants shoes", "hat:.6 glasses:.5 gloves:.6 watch:.3")
style("tourist", "tourist", "tourist:4.5 beach:1.2 summer:1 floral:.5 casual:.5 sandals:1.5 sneakers:1 formal:-5 club:-4 office:-5 leather:-3 punk:-4 goth:-4 military:-5 hunting:-3 heels:-4 boots:-4 luxe:-2 rude:-1.5 gym:-1 swim:-2 shabby:-1.5 guns:-5 costume:-3 hiphop:-1.5 street:-1 team:-.5",
      "teal:.5 orange:.5 pink:.4 yellow:.4 white:.3", "5 top shorts shoes; 1 dress shoes; 1 top shorts shirt shoes", "4 top shorts shoes; 4 shirt shorts shoes", "hat:.85 glasses:.85 bracelet:.3 watch:.3 socks:.3")
style("work", "on the job", "work:4.5 plaid:.6 denim:.7 western:.3 boots:3 vintage:.4 shabby:.3 formal:-5 swim:-6 beach:-5 heels:-6 sandals:-6 flats:-5 sneakers:-2 glam:-6 club:-6 luxe:-5 office:-5 cute:-3 tourist:-3 rude:-1.5 gym:-2.5 hiphop:-2 sexy:-5 costume:-3 leather:-.2 military:-1 guns:-3 camo:-1.5 floral:-4",
      "beige:.6 brown:.6 blue:.5 gray:.3", "4 top pants shirt shoes; 3 shirt pants shoes; 1 top pants shoes", "4 top pants shirt shoes; 3 shirt pants shoes; 2 top pants jacket shoes; 2 top pants shoes", "hat:.5 watch:.3 gloves:0 glasses:.1")
style("cozy", "cozy", "cozy:4 knit:.8 warm:.8 plain:.4 casual:.4 cute:.3 sneakers:.8 sleep:.3 formal:-5 swim:-6 beach:-3 club:-5 glam:-4 leather:-3 heels:-6 sexy:-3 denim:-1.5 latex:-6 shabby:-2 loud:-1.5 rude:-4 hunting:-3 camo:-2 military:-3 boots:.4 hiphop:-1 office:-2 punk:-3 goth:-2.5 tourist:-1.5 costume:-4 vintage:-.5 gym:-.3 sandals:-.3",
      "beige:.6 gray:.7 white:.4 brown:.4 pastel:.3", "5 hoodie pants shoes; 4 sweat pants shoes; 1 sweat shorts shoes; 1 top pants jacket shoes", "5 hoodie pants shoes; 4 sweat pants shoes", "hat:.25 socks:.4 ears:.2")
style("sleep", "pajamas", "sleep:5 cozy:2.5 cute:.5 plain:.3 sandals:2 linen:.2 formal:-6 swim:-5 denim:-6 leather:-6 heels:-6 boots:-4 sneakers:-3 club:-5 loud:-1 rude:-3 warm:-1 flats:-3 gym:-1 street:-1.5 hiphop:-1 military:-5 office:-5 shabby:-1 beach:-1 costume:-3",
      "white:.4 pastel:.7 gray:.4", "5 top shorts shoes; 2 top pants shoes", "4 top shorts shoes; 3 top pants shoes", "socks:.5")
style("crime", "up to no good", "crime:4 military:.5 street:.5 plain:.8 guns:.5 boots:1.5 sneakers:.8 formal:-5 swim:-6 beach:-5 floral:-6 cute:-4 glam:-5 tourist:-6 loud:-3 sandals:-6 heels:-6 flats:-4 luxe:-4 gym:-.5 rude:-2 sexy:-4 costume:-.8 team:-3 golf:-6 vintage:-.5 print:-1 hunting:-1 shabby:-1",
      "black:3.5 gray:.5 white:-2 pink:-4 yellow:-4 orange:-4 teal:-3 red:-2 beige:-2 blue:-1.5 purple:-3 brown:-1", "5 hoodie pants shoes mask; 2 top pants jacket shoes mask", "5 hoodie pants shoes mask; 2 top pants jacket shoes mask", "gloves:.2 watch:.2")
style("trashy", "rough week", "shabby:4 vintage:1.2 rude:1 grunge:.6 casual:.4 denim:.3 sandals:1 sneakers:.8 formal:-6 luxe:-6 glam:-5 office:-6 heels:-5 preppy:-5 club:-3 swim:-3 flats:-3 cute:-1.5 latex:-4 sparkle:-4 golf:-5",
      "", "5 top shorts shoes; 3 top pants shoes; 1 sweat pants shoes", "4 top shorts shoes; 4 top pants shoes; 1 sweat pants shoes", "hat:.5 glasses:.2")
style("patriot", "stars and stripes", "patriot:6 denim:1 biker:.3 western:.4 summer:.3 tourist:.2 sneakers:1 boots:.8 formal:-4 heels:-2 floral:-2 swim:0 goth:-3 rude:-1 costume:-3 office:-4 gym:-.5 hiphop:-1 shabby:-.5".replace(" swim:0", ""),
      "red:1.2 white:1 blue:1.2 navy:.5", "4 top shorts shoes; 2 top pants shoes; 1 bra shorts shoes", "4 top shorts shoes; 3 top pants shoes", "hat:.9 glasses:.7 bracelet:.7")
style("cute", "cute", "cute:4 y2k:.6 preppy:.4 floral:.5 knit:.4 satin:.3 sandals:.3 flats:1 sneakers:.8 heels:.2 formal:-2 swim:-4 military:-6 camo:-5 hunting:-6 leather:-1.5 punk:-3 goth:-3 rude:-6 shabby:-4 work:-5 guns:-6 biker:-4 racing:-4 gym:-1.2 hiphop:-1.5 tourist:-1.5 latex:-6 costume:-4 club:-.3 sexy:-.8 western:-1 loud:-.5 animal:-.6",
      "pink:1.4 pastel:1.2 white:.6 purple:.4", "4 top skirt shoes; 3 dress shoes; 2 top shorts shoes; 1 top pants jacket shoes; 1 hoodie skirt shoes", "4 top shorts shoes; 3 top pants shoes; 2 sweat pants shoes", "ears:.6 neck:.5 bracelet:.5 hat:.2 glasses:.35")
style("minimal", "clean and simple", "plain:4 office:.3 casual:.4 linen:.2 luxe:.3 print:-4 loud:-6 rude:-6 shabby:-6 vintage:-1.5 floral:-5 camo:-6 animal:-6 sparkle:-4 plaid:-4 stripe:-1.5 tourist:-6 team:-6 sneakers:1.5 boots:-.5 flats:.8 heels:.3 swim:-6 gym:-1 costume:-6 hiphop:-2.5 denim:.2 y2k:-1 cozy:-.5 sexy:-1 club:-1 warm:0".replace(" warm:0", ""),
      "black:1.2 white:1.2 gray:.6 beige:.6", "4 top pants shoes; 2 onepiece pants jacket shoes; 1 shirt pants shoes; 1 top skirt shoes", "5 top pants shoes; 2 top pants jacket shoes; 1 shirt pants shoes", "watch:.6 glasses:.4 ears:.4 neck:.2")
style("loud", "loud", "loud:4 print:1.5 animal:1.2 sparkle:.8 costume:.4 floral:.8 plain:-5 office:-3 formal:-1 swim:-3 shabby:-2 work:-3 sneakers:.8 rude:.2 casual:-.6 boots:.2 vintage:-.7",
      "neon:1.2 pink:.5 yellow:.5 orange:.5 purple:.4 gold:.3 black:-.8 gray:-1 white:-.3", "3 top pants shoes; 2 dress shoes; 2 top skirt shoes; 2 top shorts shoes", "4 shirt pants shoes; 3 shirt shorts shoes; 2 top pants shoes", "glasses:.8 hat:.6 neck:.4 ears:.5")
style("winter", "cold weather", "warm:4 cozy:1.5 boots:2.5 knit:.8 leather:.3 summer:-6 beach:-6 swim:-6 sandals:-8 sexy:-3 heels:-3 linen:-4 formal:-.5 flats:-1.5 tourist:-3 shabby:-1.5 rude:-3 gym:-.5 loud:-.7 sneakers:.2 costume:-4 club:-1 office:-.5 plaid:.3",
      "white:.4 gray:.5 black:.4 brown:.5 navy:.3", "4 top pants jacket shoes; 3 sweat pants jacket shoes; 3 hoodie pants jacket shoes; 2 sweat pants shoes", "4 top pants jacket shoes; 3 sweat pants jacket shoes; 3 hoodie pants jacket shoes; 1 sweat pants vest shoes", "hat:.75 ears:.2 watch:.3")
style("costume", "costume", "costume:5 loud:1 swim:-2 formal:-.5 sneakers:.4 boots:.6 shabby:-1", "", "3 coverall shoes; 2 top pants shoes mask; 1 dress shoes mask", "3 coverall shoes; 4 top pants shoes mask", "glasses:.4 hat:.2")

# words = what they mean. style:how much, color:x, print:tag, kw:word (pieces with that word in their name), no:slot, need:slot, plain names of tags with +/-
W = """
beach beachy seaside seashore shore coastal coast ocean oceanside sand sandy sunbathe sunbathing tan tanning tropical tropic island islands vacation vacay holiday springbreak caribbean bahamas hawaii hawaiian cancun ibiza lifeguard surf surfer surfing palm palms seafood volleyball tiki aloha wave waves boardwalk paradise = beach:1
pool poolside swim swimming swimmer swimwear jacuzzi hottub spa sunbed waterpark = pool:1
yacht boat boating sailing sail cruise marina nautical = beach:.6 luxe:.6 color:white color:navy
summer summery summertime hot heat sunny sun sunshine july august june = beach:.6 casual:.5 +summer
spring springtime easter garden picnic brunch flower flowers floral blossom botanical = cute:.6 boho:.6 +floral
fall autumn autumnal october november thanksgiving harvest pumpkin = vintage:.5 cozy:.7 color:brown color:orange
winter wintery cold snow snowy snowboard ski skiing freezing ice december january february blizzard chilly northern = winter:1
christmas xmas santa festive = winter:.4 color:red color:green
halloween spooky scary haunted costume costumes clown horror slasher creepy = costume:.6 goth:.5 need:mask
rain rainy stormy storm = winter:.5 street:.4 color:gray
club clubbing clubby nightclub nightlife night party partying partywear dance dancing dancer dancefloor dj bar bars bottle bottles vip rave raver edm techno house afterparty shots drunk disco nightout birthday bday nye = club:1
rave raver edm techno glow = eighties:.7 club:.6 color:neon
disco seventies 70s funky funk groovy = club:.6 vintage:.7 +sparkle +loud color:gold color:orange
stripper pole baddie bombshell sexy seductive hottie spicy sultry sensual lingerie = club:1 +sexy
baddie insta influencer instagram = club:.5 y2k:.6
date dating romantic romance valentine valentines love lover dinner restaurant anniversary girlfriend boyfriend flirty wine = date:1
rich wealthy money millionaire billionaire boujee bougie bougee expensive luxury luxurious lux luxe designer posh fancy classy class elegant elegance sophisticated mansion penthouse riviera monaco ceo mogul king queen royal royalty heiress oldmoney = luxe:1
oldmoney old-money aristocrat = preppy:.8 luxe:.7 -print -club +linen
formal gala wedding prom ballroom ball redcarpet premiere awards oscars suited black-tie blacktie opera ceremony graduation bride groom bridesmaid = formal:1
bride bridal = formal:.6 color:white
funeral mourning church baptism mass = formal:1 color:black -sparkle -sexy -club
church = formal:.4 color:white
office business work meeting interview corporate professional job boardroom lawyer attorney court courtroom secretary banker accountant realtor teacher boss politician senator president agent = office:1
casual everyday regular basic ordinary chill chilling relaxed relax easy errands errand shopping mall grocery groceries school class student college campus = casual:1
college campus = preppy:.6 casual:.4
dad mom suburban barbecue bbq cookout grill grilling = casual:.7 tourist:.4 +plaid
street streetwear urban hypebeast hype drip drippy swag swaggy sauce fresh fly sneakerhead city downtown graffiti = street:1
hood gangsta gangster gang trap trapper rapper rap hiphop hip-hop plug dope pimp baller = hiphop:1
pimp = luxe:.4 loud:.7
mafia mob mobster godfather don hitman assassin spy secret = formal:.9 crime:0 color:black
cartel narco miami vice scarface drug lord kingpin = luxe:.8 loud:.4 +summer
gym workout fitness fit exercise training train athlete athletic sporty sport sports running runner run jog jogging yoga pilates lifting crossfit cardio muscle bodybuilder boxing boxer fighter tennis athleisure active activewear = gym:1
basketball football baseball hockey soccer game gameday game-day team fan stadium tailgate superbowl fanatic = team:1
cheerleader cheer = team:.6 cute:.6 need:skirt
biker bikers motorcycle motorbike harley rider moto chopper = biker:1
rock rocker rockstar metal metalhead band concert guitar guitarist drummer mosh = punk:1
goth gothic vampire vamp witch witchy emo dark darkness evil demon devil satan satanic alt alternative macabre undead bat cemetery graveyard villain = goth:1
devil demon satan hell hellfire = +loud color:red
emo scene = punk:.6 goth:.5
punk rebel rebellious anarchy studs spikes edgy badass bad riot = punk:1
grunge grungy nirvana seattle messy moody heartbroken breakup = grunge:1
sad depressed depression crying lonely tired sick hangover lazy bedrotting = cozy:.8 grunge:.3
cowboy cowgirl western country ranch rancher rodeo texas texan yeehaw saloon outlaw honkytonk nashville farmer farm horse bull southern hillbilly coastalcowgirl = western:1
redneck swamp gator bayou trailer florida floridaman = hunting:.5 trashy:.6 western:.3
army military soldier marine marines seal commando combat war warzone tactical sniper mercenary troops veteran camo camouflage spec-ops specops operator = military:1
hunt hunter hunting camp camping camper hike hiking hiker outdoors outdoorsy forest woods woodsy mountain mountains wilderness nature jungle safari explorer adventure lumberjack survival bigfoot = hunting:1
safari explorer jungle desert archaeologist = +linen color:beige
fish fishing fisherman angler dock pier = fishing:1
apocalypse apocalyptic post-apocalyptic wasteland zombie zombies survivor madmax fallout dystopian = grunge:.6 military:.6 +shabby +leather
cyberpunk cyber futuristic future robot sci-fi scifi tech techwear = street:.6 +latex +mesh color:black color:neon
matrix = goth:.5 -loud color:black
alien aliens ufo space astronaut galaxy cosmic = street:.4 +latex +sparkle color:silver kw:alien
vintage retro thrift thrifted thrifty thrifting secondhand classic oldschool old-school throwback nostalgic antique 60s 50s 1950s 1960s 1970s sixties fifties grandpa grandma granny old = vintage:1
80s 1980s eighties synthwave retrowave vaporwave arcade outrun aerobics = eighties:1
neon fluorescent highlighter = color:neon
90s 1990s nineties = y2k:.4 vintage:.4 grunge:.3 hiphop:.3
y2k 2000s 00s 2k noughties mcbling paris bratz = y2k:1
boho bohemian hippie hippy hippies woodstock festival coachella spiritual earthy crystal crystals cottagecore cottage folk peace artsy artist art = boho:1
fairy fairycore princess angel angelic unicorn magical = cute:.8 +lace color:pink color:white
fairy forest elf = color:green
preppy prep ivy rich-kid yale harvard academia academic library bookish nerd nerdy geek geeky smart librarian = preppy:1
golf golfer golfing tennis country-club caddie croquet = golf:1
skate skater skateboard skateboarding skatepark stoner weed 420 bmx = skate:1
gamer gaming streamer twitch esports nerd geek = skate:.5 cozy:.6 need:phones
race racer racing racecar nascar f1 formula driver driving car cars drift drifting mechanic motorsport pitstop street-racing = racing:1
mechanic garage = work:.9 racing:.3 -costume
tourist touristy sightseeing sightsee traveler travel traveling travelling airport plane flight roadtrip souvenir leonida vicecity florida miami = tourist:1
airport plane flight travel traveling travelling = casual:.6 cozy:.7 tourist:-.6
miami vicecity vice = +eighties color:pink color:teal
construction builder worker workman handyman plumber carpenter trucker truck blue-collar bluecollar labor laborer janitor delivery electrician contractor warehouse uniform = work:1
cozy comfy comfort comfortable snuggle snuggly lounge lounging loungewear home couch netflix movie warm hygge sweater soft fuzzy = cozy:1
pajamas pajama pjs pj sleep sleepy sleepover bed bedtime bedroom nap morning slumber = sleep:1
heist robbery robber rob bank burglar burglary thief steal stealing criminal crime crook sneaky stealth stealthy ninja masked jewel bandit shooter = crime:1
homeless broke poor bum hobo dirty trashy trash trailer-park ugly junkie crackhead crack hungover filthy grimy divorced = trashy:1
america american usa patriotic patriot merica murica freedom independence fourth 4th july4th flag eagle republican = patriot:1
cute adorable sweet girly girl feminine kawaii pretty soft innocent coquette dainty bubbly kitty kitten bunny teddy dollette = cute:1
coquette dollette ballet ballerina balletcore bow bows ribbon = cute:.7 +lace +satin color:pink color:white
barbie barbiecore doll dolly pinkcore = cute:.6 club:.5 color:pink color:pink
mermaid mermaidcore siren sea = beach:.7 +sparkle color:teal kw:mermaid kw:scale
minimal minimalist minimalistic simple clean plain subtle understated sleek modern neutral quiet stealth-wealth capsule scandi scandinavian model off-duty = minimal:1
clean-girl cleangirl = minimal:.7 gym:.3 color:white color:beige
crazy wild insane loud colorful colourful rainbow funny goofy silly weird random wacky ridiculous clownish chaotic chaos bright bold extra eccentric obnoxious maximalist = loud:1
rainbow pride = loud:.5 kw:rainbow color:neon
boring normal npc background = casual:.8 minimal:.4
hot sexy = +sexy
tough mean dangerous intimidating menacing = punk:.5 biker:.5 color:black
snake snakeskin python = print:animal kw:snakeskin
leopard cheetah = print:animal kw:leopard kw:cheetah
zebra = kw:zebra
tiger tigers = print:animal kw:tiger
cow cows = kw:cow
animal animals jungle-print wild-animal = +animal
crocodile alligator gator croc = kw:gator kw:alligator kw:crocodile
camo camouflage = print:camo
plaid tartan checkered checkerboard gingham = print:plaid
stripes striped stripe pinstripe pinstripes = print:stripe
sparkle sparkly sparkles glitter glittery sequin sequins shiny shimmer rhinestone rhinestones bling blinged diamond diamonds iced glam glamorous glamour = +sparkle +glam club:.6
glam glamorous glamour glitz diva hollywood vinewood celebrity celeb famous superstar star actress = club:.4 luxe:.5 +glam +sparkle
popstar pop idol kpop k-pop singer stage performer performance = club:.5 y2k:.5 +sparkle +loud
leather = +leather
denim jeans-on-jeans canadian = +denim casual:.4
lace lacy = +lace
satin silk silky velvet = +satin
latex vinyl = +latex club:.3
mesh sheer see-through fishnet = +mesh
linen = +linen
knit knitted crochet = +knit
studded = kw:studded
paisley = kw:paisley
graphic = +print
logo = +print
skull skulls = kw:skull goth:.3
flamingo flamingos = kw:flamingo tourist:.3
shark sharks = kw:shark
cherry cherries = kw:cherry kw:cherries
flames flame fire fiery = kw:flame color:red color:orange
hot-girl = club:.4 gym:.3
doctor nurse medical hospital scientist lab hazmat chemist = work:.5 minimal:.6 color:white
hazmat = need:coverall
cop police sheriff officer fbi detective investigator bodyguard security bouncer = crime:0 military:.3 minimal:.6 color:black +boots
detective investigator noir = office:.6 vintage:.5
pirate = boho:.4 goth:.5 +leather +stripe
chef cook waiter waitress barista bartender = minimal:.7 color:black color:white
prison prisoner jail inmate convict probation parole = trashy:.4 color:orange
casino gambling gambler poker vegas slots = club:.6 luxe:.7
jazz blues lounge-singer soul = luxe:.5 vintage:.5
country = western:.6
monday = office:.7
friday saturday weekend = club:.5 casual:.5
sunday = casual:.5 cozy:.4
morning coffee cafe breakfast = casual:.8 minimal:.4
latin salsa reggaeton cuban cuba havana bachata = club:.6 +summer +floral +loud
italian italy = luxe:.7 +linen
french parisian france = minimal:.6 luxe:.4 +stripe
japanese tokyo harajuku anime = street:.7 +loud
british london = punk:.3 preppy:.4 +plaid
yoga pilates = gym:.4 color:beige color:pastel
""".strip().split("\n")

# garments: the word, the slots it can be, what its name or tags should have
N = """
jeans = pants kw:jeans
pants trousers slacks bottoms = pants
slacks = pants +formal
cargos cargo = pants kw:cargo kw:cargos
sweatpants sweats = pants kw:sweatpants kw:joggers
joggers trackpants = pants kw:joggers kw:track
leggings tights yogapants = leggings
flares flared bellbottoms = leggings pants kw:flared kw:bootcut
khakis chinos = pants kw:chinos kw:chino color:beige
shorts = shorts
jorts cutoffs daisy-dukes dukes = shorts kw:denim kw:cutoffs
trunks swimtrunks boardshorts swimshorts = shorts kw:swim
hotpants = shorts kw:hot
skirt miniskirt skirts mini = skirt
sarong = skirt kw:sarong
bikini = bra+undies kw:bikini +swim
swimsuit bathingsuit onepiece monokini = onepiece kw:swimsuit
bodysuit = onepiece kw:bodysuit
dress gown sundress minidress = dress
sundress = dress +summer
gown = dress +formal
jumpsuit = dress kw:jumpsuit
romper = dress kw:romper
unitard catsuit = coverall kw:unitard
coveralls = coverall kw:coveralls
top blouse = top shirt
shirt = shirt top
buttonup buttondown dress-shirt = shirt
hawaiian-shirt = shirt kw:hawaiian
flannel = shirt kw:flannel
tshirt tee t-shirt tees = top kw:tshirt
tank tanktop wifebeater singlet = top kw:tank
croptop crop = top kw:crop
corset bustier = top bra kw:corset kw:bustier
halter = top kw:halter
polo = top sweat kw:polo
jersey = top shirt kw:jersey
turtleneck = onepiece kw:turtleneck
bra bralette sportsbra = bra
bandeau tubetop = bra kw:bandeau kw:tube
hoodie hoody hoodies = hoodie
sweater sweatshirt jumper crewneck pullover = sweat
cardigan = jacket kw:cardigan
jacket coat = jacket
blazer = jacket kw:blazer
suit tux tuxedo = jacket+pants kw:blazer kw:suit kw:creased kw:crease kw:dress +formal
tracksuit = jacket+pants kw:track kw:popper +gym
bomber = jacket kw:bomber
windbreaker = jacket kw:windbreaker
varsity letterman = jacket kw:varsity kw:baseball
vest gilet = vest
fur = jacket kw:fur
shoes footwear = shoes
boots boot = shoes +boots
heels heel stilettos stiletto pumps = shoes +heels
sneakers sneaker trainers kicks = shoes +sneakers
sandals sandal = shoes +sandals
flipflops flipflop thongs = shoes kw:flip
slides sliders = shoes kw:slides
loafers = shoes kw:loafers
espadrilles = shoes kw:espadrilles
hightops = shoes kw:high
lowtops = shoes kw:low
converse chucks = shoes kw:canvas
uggs = shoes kw:ugglies
flats = shoes +flats
cowboyboots = shoes kw:cowboy
hat = hat
cap snapback = hat kw:cap
visor = hat kw:visor
beanie = hat kw:beanie
buckethat bucket = hat kw:bucket
cowboyhat = hat kw:cowboy
headband = hat kw:headband
headscarf = hat mask kw:headscarf
bandana = hat mask kw:bandana
helmet = helmet
sunglasses glasses shades sunnies = glasses
aviators = glasses kw:aviators
goggles = glasses
necklace chain chains pendant = neck
choker = neck kw:choker
watch rolex = watch
bracelet bracelets bangles bangle = bracelet watch
ring rings = ring
earrings = ears
earring = ears
hoops hoop = ears kw:hoop
septum = ears kw:septum
nosering nosepiercing = ears kw:nose
browpiercing = ears kw:brow
piercing piercings = ears kw:septum kw:nose kw:brow kw:helix kw:medusa kw:tragus kw:mark
grillz grills goldteeth = grill
headphones earbuds airpods = phones
mask skimask balaclava = mask
gloves = gloves
hair hairstyle haircut hairdo = hair
haircolor = haircolor
blonde blond blondie = haircolor kw:blonde
brunette = haircolor kw:brown
redhead = haircolor kw:red kw:copper
ginger = haircolor kw:orange kw:copper kw:strawberry
balayage highlights = haircolor kw:balayage kw:highlights
longhair = hair kw:long
shorthair = hair kw:buzz kw:pixie kw:bob kw:crew kw:caesar kw:crop kw:short kw:induction
braids braid braided = hair kw:braid kw:cornrows
cornrows boxbraids dreads dreadlocks locs = hair kw:cornrows kw:box
ponytail = hair kw:ponytail
pigtails spacebuns = hair kw:twin kw:dutch
bun updo = hair kw:bun kw:updo kw:knot
topknot manbun = hair kw:knot kw:topknot
buzzcut buzzed bald skinhead = hair kw:buzz kw:induction
crewcut = hair kw:crew
fade skinfade = hair kw:fade
mullet = hair kw:mullet kw:skullet
mohawk fauxhawk = hair kw:mohawk kw:faux
pixiecut pixie = hair kw:pixie
bob lob = hair kw:bob kw:lob
curls curly afro = hair kw:curly kw:curls
waves wavy = hair kw:wavy kw:waves
fringe bangs = hair kw:bangs kw:fringe
curtains = hair kw:curtains
slickback slicked = hair kw:slick
flattop = hair kw:flat
quiff pompadour = hair kw:quiff kw:pompadour
spiky = hair kw:spiky kw:spikes
shaggy = hair kw:shaggy
bag purse backpack handbag = bag
socks = socks
""".strip().split("\n")
# pairs of words that are one garment or one idea
P = {"hair color":"haircolor","hair colour":"haircolor","mini skirt":"miniskirt","mini dress":"minidress","buzz cut":"buzzcut","crew cut":"crewcut","skin fade":"skinfade","box braids":"boxbraids","box braid":"boxbraids","pony tail":"ponytail","pig tails":"pigtails","space buns":"spacebuns","twin buns":"spacebuns","top knot":"topknot","man bun":"manbun","pixie cut":"pixiecut","flat top":"flattop","slick back":"slickback","slicked back":"slickback","faux hawk":"fauxhawk","long hair":"longhair","short hair":"shorthair","shaved head":"buzzcut","nose ring":"nosering","nose stud":"nosering","nose piercing":"nosering","brow piercing":"browpiercing","eyebrow piercing":"browpiercing","gold teeth":"goldteeth","gold grills":"goldteeth","gold grillz":"goldteeth","high top":"hightops","high tops":"hightops","low tops":"lowtops","low top":"lowtops","crop top":"croptop","tank top":"tanktop","tube top":"tubetop","t shirt":"tshirt","tee shirt":"tshirt","swim trunks":"trunks","swim shorts":"trunks","board shorts":"trunks","flip flops":"flipflops","flip flop":"flipflops","cowboy boots":"cowboyboots","cowboy hat":"cowboyhat",
 "bucket hat":"buckethat","ski mask":"skimask","sports bra":"sportsbra","hot pants":"hotpants","track pants":"trackpants","track suit":"tracksuit","sweat pants":"sweatpants","bathing suit":"bathingsuit","one piece":"onepiece","button up":"buttonup","button down":"buttondown","yoga pants":"yogapants","bell bottoms":"bellbottoms",
 "hip hop":"hiphop","old money":"oldmoney","new money":"rich","old school":"oldschool","red carpet":"redcarpet","black tie":"blacktie","date night":"date","movie night":"cozy","game night":"casual","girls night":"nightout","last night":"nightout","night out":"nightout","spring break":"springbreak","hot tub":"hottub","road trip":"roadtrip","high school":"school","game day":"gameday","post apocalyptic":"apocalyptic","sci fi":"scifi","mad max":"madmax",
 "vice city":"vicecity","miami vice":"miamivice","clean girl":"cleangirl","rock and roll":"rocker","rock n roll":"rocker","rock star":"rockstar","pop star":"popstar","florida man":"floridaman","coastal cowgirl":"cowgirl","trailer park":"trashy","mob wife":"mobwife","fourth of july":"patriotic","4th of july":"patriotic","new year":"party","new years":"party",
 "hot girl":"baddie","bad bitch":"baddie","tie dye":"tiedye","tony montana":"scarface","james bond":"spy","daisy dukes":"dukes","country club":"countryclub","mean girl":"y2k","mean girls":"y2k","blue collar":"construction","k pop":"kpop","fire fit":"street","fire outfit":"street","sick fit":"street","hard fit":"street","business casual":"businesscasual","smart casual":"smartcasual","navy seal":"seal","free spirit":"hippie","ivy league":"preppy","tony hawk":"skater","dress shirt":"buttonup","hawaiian shirt":"hawaiianshirt","polo shirt":"polo","denim jacket":"denimjacket","leather jacket":"leatherjacket","leather pants":"leatherpants","cargo pants":"cargos","cargo shorts":"cargoshorts","jean jacket":"denimjacket","jean shorts":"jorts","denim shorts":"jorts","bomber jacket":"bomber","varsity jacket":"varsity","fur coat":"fur","fur jacket":"fur","chino pants":"chinos","swim suit":"swimsuit","bare foot":"barefoot","up to no good":"crime","going out":"nightout","dressed up":"formal","dress up":"formal","grand theft auto":"street","dark academia":"darkacademia","winter wonderland":"winter","rich kid":"preppy","soccer mom":"suburban","jersey shore":"jerseyshore","bank job":"heist"}
W += ["cowboy cowgirl rodeo yeehaw = kw:cowboy need:hat", "businesscasual smartcasual = office:1 -print +plain", "killer murderer getaway = crime:.9", "baggy loose oversized wide slouchy = street:.2 kw:baggy kw:loose kw:oversized kw:wide", "skinny slim tight fitted = kw:slim kw:skinny kw:fitted", "cropped = kw:cropped", "ripped torn distressed destroyed = +vintage kw:ripped kw:distressed kw:frayed", "ken = cute:.5 luxe:.3 casual:.4 color:pink color:white", "miamivice = eighties:.4 luxe:.8 +linen color:pastel color:pink color:teal color:white", "mobwife = luxe:.7 club:.4 kw:leopard kw:fur +animal", "tiedye = kw:tie boho:.7", "countryclub = golf:.6 preppy:.7", "darkacademia = preppy:.8 vintage:.4 color:brown color:black", "jerseyshore = club:.7 gym:.3 +loud +sexy", "blackout = color:black minimal:.5", "swiftie = +sparkle cute:.6 club:.4", "euphoria = club:.6 y2k:.5 +sparkle color:purple"]
N += ["hawaiianshirt = shirt kw:hawaiian", "denimjacket = jacket kw:denim kw:trucker", "leatherjacket = jacket +leather", "cargoshorts = shorts kw:cargo", "leatherpants = pants kw:leather"]
COLOR_WORDS = {"black":"black","white":"white","cream":"white","ivory":"white","gray":"gray","grey":"gray","charcoal":"gray","red":"red","crimson":"red","scarlet":"red","burgundy":"red","maroon":"red","orange":"orange","coral":"orange","peach":"orange","yellow":"yellow","mustard":"yellow",
 "green":"green","olive":"green","sage":"green","lime":"green","emerald":"green","mint":"green","blue":"blue","navy":"navy","teal":"teal","turquoise":"teal","aqua":"teal","cyan":"teal","purple":"purple","violet":"purple","lavender":"purple","lilac":"purple","pink":"pink","magenta":"pink","fuchsia":"pink",
 "brown":"brown","chocolate":"brown","beige":"beige","tan":"beige","nude":"beige","camel":"beige","khaki":"beige","gold":"gold","golden":"gold","silver":"silver","chrome":"silver","pastel":"pastel","pastels":"pastel","neon":"neon"}
FILLER = "matching match couple couples duo both together then event by ex exs exes after before light dark bright pale faded station store shop place person thingy day days best cool nice good great awesome amazing favorite new color colour first last next everything guest trip night-time vibe vibes vibey vibing aesthetic aesthetics style styled stylish look looks looking outfit outfits fit fits clothes clothing wear wearing dressed fashion theme themed inspired core mode energy type kind sort like a an the and or with for of in on at to my me i im is it its this that some something someone thing things please give make want need get go going went out up very really super kinda lil little so but just he she her him his they them their jason lucia gta 6 vi be from day time ready about into as any all head toe full total whole over top-to-bottom matching match set feel feeling feels wanna gonna you your u ur lol lmao bro bruh yo hey can could would should do does put him will mood moody era ass af tf one two person guy man woman girl boy dude lady people kid look-like dress-me would-wear".split()
for g in "girl moody all".split(): FILLER.remove(g) if g in FILLER else None

# clothes for one thing only: out of place in any style that doesn't say otherwise
SPECIAL = "fishing golf racing patriot costume sleep western hunting military tourist team biker work guns rude crime".split()
QUIET = "formal office luxe date western military hunting vintage goth preppy minimal winter cozy boho grunge crime work biker".split()
SMALL_TOO = {"hiphop": "grill:.45 ears:.75 ring:.6", "club": "grill:.12", "street": "grill:.12 bracelet:.3", "loud": "grill:.2 bracelet:.4 ring:.3", "trashy": "neck:.5 grill:.15 bracelet:.3", "eighties": "neck:.5 bracelet:.5", "beach": "neck:.55 bracelet:.55 ears:.45", "tourist": "neck:.25 ears:.3",
 "biker": "ring:.4 neck:.45 ears:.45", "punk": "ring:.4", "goth": "ring:.4 ears:.85", "team": "neck:.35 bracelet:.3", "skate": "neck:.4 bracelet:.3 ears:.4", "patriot": "neck:.2 watch:.3", "western": "ears:.4 neck:.4", "vintage": "neck:.4 bracelet:.3 ring:.2", "grunge": "ring:.3", "racing": "neck:.2 ears:.2",
 "preppy": "bracelet:.35 ring:.2", "minimal": "bracelet:.3 ring:.15", "gym": "ears:.35", "casual": "ring:.12", "cozy": "neck:.2", "winter": "neck:.2"}
def main(out):
    for k, v in SMALL_TOO.items():
        l, t, c, w, m, sm = S[k]; S[k] = (l, t, c, w, m, " ".join("%s:%g" % x for x in {**d(sm), **d(v)}.items()))
    keys = list(S)
    lines = []
    def meaning(rhs, noun):
        slots, ops, both = [], [], 0
        for t in rhs.split():
            if t[0] in "+-": assert t[1:] in TAGS, t; ops.append(("OP_TAG", TAGS.index(t[1:]), 1.5 if t[0] == "+" else -3))
            elif ":" in t:
                a, b = t.split(":")
                if a == "color": ops.append(("OP_COLOR", (COLORS + ["neon", "pastel"]).index(b), 1))
                elif a == "print": ops.append(("OP_TAG", TAGS.index(b), 4))
                elif a == "kw": ops.append(("OP_WORD", b, 1))
                elif a == "need": ops.append(("OP_NEED", SLOTS.index(b), 1))
                elif float(b): ops.append(("OP_STYLE", keys.index(a), float(b)))
            else:
                assert noun, t
                if "+" in t: both = 1
                slots += [SLOTS.index(x) for x in t.split("+")]
        return slots, ops, both
    voc = {}
    for l in W:
        a, b = l.split(" = ")
        for w in a.split():
            w = w.replace("-", "")
            voc.setdefault(w, []); voc[w] += meaning(b, False)[1]
    nouns = {}
    for l in N:
        a, b = l.split(" = ")
        for w in a.split(): nouns[w.replace("-", "")] = meaning(b, True)
    for c, m in COLOR_WORDS.items():
        if c in voc: voc[c] = [o for o in voc[c] if o[0] != "OP_COLOR"]
    words = []
    with open(out, "w", encoding="utf-8") as o:
        o.write("// GENERATED by tools/vibes.py\n")
        o.write("struct Style { const char *key, *label; float tags[TAGS]; float colors[COLORS + 2]; const char *women, *men; float small[SLOTS]; };\nstatic const Style kStyles[] = {\n")
        for k, (label, tg, cl, wo, me, sm) in S.items():
            t, c, m = d(tg), d(cl), d(sm)
            for x in SPECIAL: t.setdefault(x, -1.2)
            if k in QUIET: c.setdefault("neon", -1.6)
            for x in t: assert x in TAGS, (k, x)
            for x in m: assert x in SLOTS, (k, x)
            for r in (wo + ";" + me).split(";"):
                for x in re.split(r"[ |]", r.strip())[1:]: assert x in SLOTS, (k, x)
            o.write('{"%s","%s",{%s},{%s},"%s","%s",{%s}},\n' % (k, label, ",".join("%g" % t.get(x, 0) for x in TAGS), ",".join("%g" % c.get(x, 0) for x in COLORS + ["neon", "pastel"]), wo, me, ",".join("%g" % m.get(x, 0) for x in SLOTS)))
        o.write("};\nenum OpKind : uint8_t { OP_STYLE, OP_TAG, OP_COLOR, OP_WORD, OP_NEED };\nstruct Op { OpKind kind; int16_t at; float much; const char* word; };\nstatic const Op kOps[] = {\n")
        n = 0
        def put(ops):
            nonlocal n
            a = n
            for k, x, y in ops: o.write("{%s,%d,%g,%s},\n" % (k, 0 if isinstance(x, str) else x, y, '"%s"' % x if isinstance(x, str) else "nullptr")); n += 1
            return a, len(ops)
        vv = [(w, put(ops)) for w, ops in sorted(voc.items())]
        nn = [(w, sl, put(ops), both) for w, (sl, ops, both) in sorted(nouns.items())]
        o.write("};\nstruct Word { const char* w; uint16_t at, n; };\nstatic const Word kWords[] = {\n" + "".join('{"%s",%d,%d},\n' % (w, a, k) for w, (a, k) in vv))
        o.write("};\nstruct Noun { const char* w; int8_t slots[3]; uint8_t both; uint16_t at, n; };\nstatic const Noun kNouns[] = {\n" + "".join('{"%s",{%s},%d,%d,%d},\n' % (w, ",".join(str(x) for x in (sl + [-1, -1])[:3]), both, a, k) for w, sl, (a, k), both in nn))
        o.write("};\nstruct Pair { const char *from, *to; };\nstatic const Pair kPairs[] = {\n" + "".join('{"%s","%s"},\n' % p for p in P.items()))
        o.write("};\nstruct ColorWord { const char* w; uint8_t c; };\nstatic const ColorWord kColorWords[] = {\n" + "".join('{"%s",%d},\n' % (w, (COLORS + ["neon", "pastel"]).index(c)) for w, c in COLOR_WORDS.items()))
        o.write("};\nstatic const char* const kFiller[] = {" + ",".join('"%s"' % w for w in sorted(set(FILLER))) + "};\n")
    for v in P.values(): assert v in voc or v in nouns or v == "barefoot", v
    print(len(S), "styles,", len(voc), "words,", len(nouns), "garment words")
if __name__ == "__main__": main(sys.argv[1])
