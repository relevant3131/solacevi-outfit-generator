#!/usr/bin/env python3
"""The clothing list, with what each piece is like: names -> slot, colors and style tags.
make_items.py wardrobe_catalog.inc OUT.inc     (the menu's own list; its ids and names are the game's)"""
import re, sys, json, collections
sys.path.insert(0, __file__.rsplit('/', 1)[0])

SLOTS = "top shirt sweat hoodie jacket vest bra onepiece dress coverall pants shorts skirt undies leggings shoes socks hat glasses neck bracelet watch ring ears grill phones mask gloves bag helmet armor hair haircolor other".split()
CAT = {"T-Shirts & Tops":"top","Shirts":"shirt","Sweatshirts":"sweat","Hoodies":"hoodie","Jackets & Coats":"jacket","Vests & Gilets":"vest","Bras & Bikini Tops":"bra",
 "Bodysuits & Swimsuits":"onepiece","Dresses & Jumpsuits":"dress","Coveralls & Unitards":"coverall","Pants":"pants","Shorts":"shorts","Skirts":"skirt","Bikini Bottoms & Leggings":"undies",
 "Leggings":"leggings","Shoes":"shoes","Socks":"socks","Hats & Caps":"hat","Glasses":"glasses","Necklaces & Chains":"neck","Bracelets":"bracelet","Watches":"watch","Rings":"ring",
 "Piercings & Earrings":"ears","Headphones & Earbuds":"phones","Masks":"mask","Gloves":"gloves","Bags":"bag","Helmets":"helmet","Body Armor":"armor","Hairstyles":"hair","Hair Color":"haircolor",
 "Facial Hair":"other","Makeup":"other","Nails":"other","Tattoos":"other","Eyebrows":"other","Facial Hair & Brow Color":"other","Grills":"grill","Chest Hair":"other"}
# the game's body place each list goes to (the menu's own kParts): the first of each
PART = {"top":"tshirts","shirt":"shirts","sweat":"sweatshirts","hoodie":"hoodies","jacket":"jackets","vest":"vests","bra":"bras","onepiece":"swimsuit","dress":"dress","coverall":"costume","pants":"pants",
 "shorts":"shorts","skirt":"skirts","undies":"undies","leggings":"pants","shoes":"shoes","socks":"socks","hat":"hats","helmet":"helmets","mask":"masks","glasses":"shades","phones":"headphones","neck":"necklaces",
 "watch":"watches","bracelet":"bracelets","ring":"rings","gloves":"gloves","bag":"backpacks","armor":"armortorso","ears":"piercings","grill":"teethaccs","hair":"hair","haircolor":"haircolor","other":""}

TAGS = """beach swim club sexy glam luxe formal office casual street hiphop gym team biker leather western military hunting goth punk grunge vintage y2k boho preppy skate racing tourist work cozy sleep summer
warm plain loud shabby patriot eighties golf fishing cute heels boots sneakers sandals flats denim animal floral camo plaid stripe sparkle lace satin mesh print latex knit linen crime costume rude guns""".split()
assert len(TAGS) <= 64, len(TAGS)

B = r'\b'
def rx(s): return re.compile(s, re.I)
# (slots or "", pattern in "name | variant", tags)
RULES = [(a.split(), rx(p), t.split()) for a, p, t in [
 # materials and prints
 ("", r'\bdenim|\bjeans?\b|trucker jacket|indigo|\bcutoffs?\b|(sand|bleach|gray|acid|bleached) wash|bleach(ed)? wash|overdye|cutoff mini', "denim"),
 ("", r'leather|suede|biker jacket', "leather"), ("", r'leopard|cheetah|tiger print|tiger rhine|snake|zebra|croc|gator|alligator|cow print|pony hair|animal', "animal"),
 ("", r'floral|botanical|hula|palms?\b|tropical|flower|ditsy|roses|hawaiian|leaves|\bleaf\b', "floral"), ("", r'camo\b|camouflage', "camo"), ("", r'plaid|checker|checked|gingham|tartan|flannel|grid|windowpane', "plaid"),
 ("", r'strip(ed?|es)\b|pinstripe', "stripe"), ("", r'sequin|rhinestone|glitter|diamant|sparkl|crystal|bejewel|iridescent|metallic|diamond|pav', "sparkle glam club"),
 ("", r'\blace\b', "lace sexy"), ("", r'satin|silk|velvet', "satin"), ("", r'\bmesh\b|\bnet\b|fishnet', "mesh"), ("", r'latex|oil slick', "latex club goth sexy"),
 ("", r'knit|cardigan|sweater|crochet', "knit"), ("", r'linen|seersucker|viscose|espadrille|straw\b|raffia|jute', "linen summer"),
 ("", r'camo|tiger stripe', "print"), ("", r'print|paisley|abstract|ornate|jacquard|tie dye|ombr|geometric|brushstroke|marbled|graffiti|polka|swirl|tiled|patchwork|monogram|baroque|jazzy', "print loud"),
 ("", r'stained|ripped|distressed|worn\b|shabby|scuffed|dirty|holey|disheveled|weathered|second-hand|pre-loved|pre-owned|used\b|frayed|faded|old\b|paint|aged|cheap|bargain|discount|bleach tie', "vintage"),
 ("", r'stained|shabby|scuffed|dirty|holey|disheveled|paint stain|paint splatter|cheap|bargain|discount|worn white|bleach tie|sun bleached', "shabby"),
 # clubs, luxe, formal
 ("dress", r'mini dress|bodycon', "club sexy"), ("dress", r'adorn|side stripe|t-shirt dress|romper', "casual street"), ("dress", r'maxi|side slit|linen', "summer boho beach"), ("dress", r'jumpsuit|slip dress|strappy bodycon', "luxe glam formal"),
 ("dress", r't-shirt dress', "tourist beach cute"), ("dress", r'heat|zipped sleeveless|thin cross strap', "gym"), ("dress", r'crochet', "beach boho"), ("dress", r'martini|zkee|newspaper', "loud"),
 ("dress", r'satin slip|scoop neck side slit|single slit|sleeveless mini|spaghetti', "glam"), ("dress", r'knit mini|peep hole', "cute club"),
 ("dress", r'ferruccio|sessanta', "luxe"), ("dress", r'single slit mini dress \| .*pinstripe|strapless fitted jumpsuit|satin slip dress \| ruby', "office formal"),
 ("top", r'corset|bustier|halter|bra top|ruched|one shoulder|cami\b|backless|bralette', "club sexy"), ("top", r'corset', "goth glam"), ("top", r'cami\b', "cute y2k"), ("top", r'studded', "punk glam"), ("top", r'bustier', "glam"),
 ("top shirt bra", r'santo capra|ferruccio|sessanta|stacha|didier|médaillon', "luxe glam"), ("shirt", r'blouse', "office formal luxe"), ("shirt", r'bra top|one shoulder|twist halter', "club sexy"), ("shirt", r'shrug', "boho cute"),
 ("bra", r'bustier|hoop bandeau|ring-linked|balcony bra', "club sexy"), ("bra", r'bandeau|tube top', "y2k club summer"),
 ("onepiece", r'cutout|plunge', "sexy club"), ("onepiece", r'swimsuit', "swim beach"), ("onepiece", r'bodysuit|net sleeveless', "club street"), ("onepiece", r'turtleneck', "plain office formal"), ("onepiece", r'lightning|studded', "punk goth"), ("onepiece", r'bigness', "hiphop"),
 ("bra undies", r'bikini|micro', "swim beach"), ("bra undies", r'ring-linked|stacha', "luxe"),
 ("skirt", r'mini', "club cute y2k sexy"), ("skirt", r'pleated', "preppy cute goth"), ("skirt", r'pencil', "office formal"), ("skirt", r'cargo', "street y2k"), ("skirt", r'cutoff', "casual"), ("skirt", r'sarong|maxi', "beach boho summer"),
 ("skirt", r'high split', "glam formal"), ("skirt", r'sports', "gym golf preppy team"), ("skirt", r'jersey', "casual"), ("skirt", r'ruched', "cute casual"),
 ("pants", r'dress pants|suit pants|pressed crease', "formal office luxe"), ("pants", r'chino|linen', "preppy office casual"), ("pants", r'linen|drawstring', "beach summer boho"), ("pants", r'leather|latex|laced', "club biker goth punk"),
 ("pants", r'cargo', "street military"), ("pants", r'hunting|duck camo|leafy|forest camo', "hunting"), ("pants", r'jogger|sweatpants|track pants|popper', "gym street cozy"), ("pants", r'popper|track pants', "vintage hiphop"), ("pants", r'sweatpants|terry', "cozy sleep"),
 ("pants", r'baggy|loose fit|wide leg', "hiphop skate street y2k"), ("pants", r'jeans', "casual"), ("pants", r'skinny|slim', "casual club"), ("pants", r'bootcut', "western y2k"), ("pants", r'ripped|distressed|frayed|patched', "grunge punk"),
 ("pants", r'embroidered|studded', "western y2k"), ("pants", r'logger|utility|work|kneepad|tactical', "work"), ("pants", r'tactical|kneepad', "military guns crime"), ("pants", r'motocross', "racing"), ("pants", r'high waisted zip', "club street"),
 ("pants", r'mom jeans|straight', "vintage casual"), ("pants", r'satin|sequin', "glam club"), ("pants", r'santo capra', "luxe loud"), ("pants", r'swingers|wrath|pounders|penetrators|college', "team"), ("pants", r'dress pants|suit', "plain"),
 ("shorts", r'swim|board shorts', "swim beach summer"), ("shorts", r'swim shorts.*(black & gold|santo)', "luxe"), ("shorts", r'beach', "beach summer"), ("shorts", r'denim|cutoff', "casual summer beach"), ("shorts", r'hot pants|short cutoffs|open denim|ripped denim', "sexy club"),
 ("shorts", r'cargo', "casual street summer"), ("shorts", r'chino|pressed', "preppy golf office summer"), ("shorts", r'track|training|bike|cycle|eris|heat|sports|basketball', "gym"), ("shorts", r'basketball|manatees|narcos|flamingos|penetrators|panic', "team hiphop"),
 ("shorts", r'lounge|pajama|cotton shorts|terry', "cozy sleep"), ("shorts", r'pajama', "sleep cute"), ("shorts", r'crochet', "beach boho"), ("shorts", r'bigness|777|ahol|stacha|saute|adorn', "street hiphop"), ("shorts", r'high waisted denim|crease', "cute"), ("shorts", r'tactical', "military"), ("shorts", r'gill joy', "fishing"),
 ("leggings", r'', "gym"), ("leggings", r'flared', "y2k cute street boho"), ("leggings", r'split flared', "club luxe glam"), ("leggings", r'fishnet', "goth punk club"),
 ("coverall", r'unitard', "gym street"), ("coverall", r'hazmat|coveralls', "work costume"),
 # jackets, hoodies, sweats
 ("jacket", r'blazer|suit jacket', "formal office luxe"), ("jacket", r'biker', "biker punk"), ("jacket", r'bomber', "street"), ("jacket", r'trucker|denim', "casual vintage"), ("jacket", r'fur|sequin', "glam luxe club warm"),
 ("jacket", r'racer|racing', "racing biker"), ("jacket", r'windbreaker|track jacket', "gym street vintage"), ("jacket", r'baseball jacket|varsity', "preppy team vintage"), ("jacket", r'cardigan', "cozy preppy cute"), ("jacket", r'shrug', "cute y2k boho goth"),
 ("jacket", r'jungle|army|camo', "military"), ("jacket", r'chore', "work"), ("jacket", r'harrington|collared bomber', "preppy vintage"), ("jacket", r'flamingos|manatees|swingers|pounders|disruptors|wrath', "team"), ("jacket", r'skull|graphic patches|studded|void', "punk goth"),
 ("jacket", r'studded trucker', "western"), ("jacket", r'cropped denim', "y2k cute"), ("jacket", r'bad luck|andy|lugrats|redwood', "biker"), ("jacket", r'', "warm"), ("jacket", r'double pocket|twin pocket', "work casual"),
 ("hoodie", r'', "street cozy hiphop warm casual"), ("hoodie", r'777|abuse|camnut|void|vinyl', "punk goth"), ("hoodie", r'key lento', "tourist"), ("hoodie", r'bigness|drip drops|overthot|shodi|santo|strapz|adorn', "hiphop"), ("hoodie", r'heat|onguard|eris', "gym"),
 ("hoodie", r'baddie', "cute y2k gym"), ("sweat", r'', "cozy casual warm"), ("sweat", r'polo|knitted v neck|zip neck', "preppy golf office"), ("sweat", r'college|university|state|beavers|football', "preppy team"), ("sweat", r'army', "military"), ("sweat", r'key lento|vice city|ocean beach', "tourist"),
 ("sweat", r'eris|heat|onguard', "gym"), ("sweat", r'ahol|drip|crash out|quarters|slinger', "street hiphop"), ("vest", r'', "hunting work warm"),
 # shirts and tops
 ("shirt", r'hawaiian|resort|beach shirt', "beach summer tourist"), ("shirt", r'cuban', "beach summer luxe"), ("shirt", r'flannel|plaid|checked|checker', "work grunge western"), ("shirt", r'yoke|twin pocket|denim shirt|classic fit', "western work"), ("shirt", r'slim fit long|satin|linen long|long sleeve cuban', "formal office"),
 ("shirt", r'satin shirt|snakeskin|velvet', "club luxe"), ("shirt", r'jersey', "team hiphop"), ("shirt", r'linen|short sleeve', "summer casual"), ("shirt", r'military|tactical', "military"), ("shirt", r'tactical', "hunting guns"), ("shirt", r'crochet', "boho beach"), ("shirt", r'rib knit', "preppy vintage luxe"),
 ("shirt", r'oversized linen', "beach office boho"), ("shirt", r'japan', "loud"), ("shirt", r'ferruccio', "luxe loud"),
 ("top", r't-shirt|crew neck|henley', "casual"), ("top", r'tank', "casual summer"), ("top", r'jersey(?! t-shirt)', "team hiphop"), ("top", r'basketball|baller|topolski|bernard|bowery|ericks|richardson|trinh|marcus 69|rivers|mack', "team"),
 ("top", r'crop|cropped', "cute summer y2k"), ("top", r'long sleeve|mesh', "street"), ("top", r'mesh long', "goth club"), ("top", r'polo', "preppy golf"), ("top", r'raglan|ringer|baseball shirt|vintage|retro|striped', "vintage"), ("top", r'raglan|ringer|anna rex|scarf', "y2k"),
 ("top", r'ajax|venus fitness|dynamix|zenith|heat|eris|muscle|half zip|baddie', "gym"), ("top", r'247|big chug|road sign', "street racing"), ("top", r'v-rock|liberty rock|void|vinyl|circles of hell|777|zombie|hell|evacuator|slaughter|menslaughter|skull|dolls|righteous|cobra|abuse|studded|stud outline', "punk grunge goth"),
 ("top", r'western motorc|steel horse|bravado|gauntlet|hardy wheels|imponte|dominator|baldur|shitzu|maibatsu|donk|lost alien|mudflap', "biker racing"), ("top", r'alpha gas|redwood|clarion|atomic racing|super raceway|motocross', "racing"), ("top", r'motocross', "costume"),
 ("top", r'gator howling|ranch|hinterland|thrillbilly|mud club|watson bay|goodwin', "western hunting"), ("top", r'u\.s\.a\.m|army|combat|frontline', "military"), ("top", r'ammunation|ammu-nation|quickscope|scorpio nipper|falco ammunition|handgun|killtell|shoot first|smoking barrels|lady gun|track marks|ammotional', "guns"),
 ("top", r'reel|lure|anglers|rusty anchor|gill joy|big daddy bass|marine|hurricane|manatee', "fishing"), ("top", r'key lento|vice city|vice beach|ocean beach|leonida|map of|island dreams|flamingo|mermaid|sundown|washington beach|palms|twin shells|tanned tushy|windsurf|surf|nauti-gal|daiquiri|capri|sunset', "tourist beach summer"),
 ("top", r'manatees|narcos|pounders|jackals|wrath|swingers|saints|knights|marathon|cities? beavers', "team"), ("top", r'drip drops|real dimez|crash out|k-chat|infoe|hoxxoh|crome|faile|slinger|adorn|saute|overthot|deviant|bigness|2hype|mid\b|cleon|d\*face|ahol|atomik|camnut|this/that|shodi|santo', "street hiphop"),
 ("top", r'patriot|america\b|usace|us army|us airlines|presidents', "patriot"), ("top", r'swolemate', "gym"), ("top", r'pajama', "sleep"), ("top", r'slim crew neck|crew neck t-shirt|scoop neck|slim fit tank|basic|boxy|fitted tank|rib knit|regular ringer', "plain"), ("top", r'aaa (cat|tiger)|kitty|pussycat|bunny|leopard star|cherries|heart|princess', "cute"),
 ("top", r'cone castle|superstar cafe|peace|tie dye|peyote', "boho"), ("top", r'(golf)', "golf"), ("top", r'crochet', "beach boho summer"), ("top", r'henley|creased', "western work"), ("top", r'disco', "club eighties"), ("top", r'vice city graphic|vice city stylized|vice city t-shirt|vice city outline', "eighties"),
 ("top bra", r'sports bra|cross strap bra|cutout (bra|top)|racerback|thin strap bra|long sleeve top \| (aqua|black space|gray space|dark red)|halterneck cotton', "gym"),
 ("", r'big booty|pussies|got wood|cornhole|tushy|dirty buoy|latinas|sob t-shirt|hard-on|just the tip|penetrators|cherry popper|hookers|swallow|swig|booty|mutha|loaded|meat shield|private security|dump him|got piped|smoke t-shirt|probe this', "rude loud"),
 # shoes
 ("shoes", r'stiletto|heel|court shoe|knee high|wedge', "heels"), ("shoes", r'stiletto|court|peep toe', "club glam formal luxe sexy"), ("shoes", r'court shoes|block heel sandals', "office"), ("shoes", r'boots|ugglies', "boots"), ("shoes", r'knee high', "club sexy glam"), ("shoes", r'cowboy', "western"),
 ("shoes", r'combat|platform', "goth punk grunge"), ("shoes", r'platform boots', "club"), ("shoes", r'logger|work boots|moc toe|hiking', "work hunting"), ("shoes", r'tactical', "military guns crime"), ("shoes", r'combat', "military"), ("shoes", r'motocross', "racing"), ("shoes", r'ankle boots|chelsea', "casual luxe club"),
 ("shoes", r'logger|work boots|cushion logger', "biker grunge"), ("shoes", r'ugglies', "cozy cute y2k warm"), ("shoes", r'slides|flip flops|sandals|espadrille', "summer"), ("shoes", r'slides|flip flops|sandals', "sandals"), ("shoes", r'flip flops|sandals|espadrille', "beach"),
 ("shoes", r'slides', "gym cozy street"), ("shoes", r'fluffy', "sleep cute"), ("shoes", r'jeweled|gladiator|wedge|cross strap sandals|h strap|t-strap', "boho"), ("shoes", r'pearl', "luxe office"), ("shoes", r'ballet flats|loafer|oxford|brogue|monk|espadrille|woven leather', "flats"), ("shoes", r'loafer|oxford|brogue|monk', "formal office luxe preppy"),
 ("shoes", r'ballet', "cute office"), ("shoes", r'sneaker|high tops?|low tops?|slip-ons|rook|strife|rise low|tennis|athletic|skate shoe|runner|running|trainer', "sneakers"), ("shoes", r'canvas|classic low|slip-on|skate shoe', "skate casual grunge"), ("shoes", r'canvas|classic high', "punk"),
 ("shoes", r'rook|strife|rise low|high tops', "hiphop street"), ("shoes", r'runner|running|trainer|athletic', "gym"), ("shoes", r'tennis|leather sneakers|leather low', "preppy casual golf"), ("shoes", r'mono|white$', "plain"), ("shoes", r'sessanta|santo|le chien|sc thick|sn knee|horsebit', "luxe"),
 ("shoes", r'narcos|flamingos', "team"), ("shoes", r'retro|vintage|aged|classic (running|athletic)', "vintage"), ("shoes", r'bocadillos', "tourist"),
 # hats and the small things
 ("hat", r'\bcap\b|visor', "casual"), ("hat", r'cowboy', "western"), ("hat", r'bucket', "street y2k hiphop"), ("hat", r'bucket hat \| .*woven|raffia|panama|sun hat|straw|andres|three sheets', "beach summer"), ("hat", r'panama|sun hat', "luxe"), ("hat", r'visor', "golf gym beach"), ("hat", r'beanie', "skate street warm grunge cozy"),
 ("hat", r'army|boonie|quickscope|aimtru|phil', "military"), ("hat", r'hunting|camo|boonie|mud club|ranch|redneck|stanley|millport|king gator|buck and bait|watson|stronghold|thrillbilly', "hunting"), ("hat", r'raceway|racing|speedway|rod|redwood|alpha|lc cycles', "racing"), ("hat", r'headscarf|tied (head)?ban|headband', "boho y2k"), ("hat", r'adorn tied', "hiphop"),
 ("hat", r'vice beach|vc |key lento|island|flamingo|mermaid|leonida|marina|anchor|daiquiri', "tourist beach"), ("hat", r'(lc|ls|vc) .*(cap|visor)|flying bravo|dodos|baseball cap', "team"), ("hat", r'fur ', "glam loud warm"), ("hat", r'eris|heat|onguard', "gym"), ("hat", r'lure|hookers|rusty anchor|boonie', "fishing"), ("hat", r'drip|real dimez|shodi|strapz|stacks|crome|mid |don.t pmo|adorn|bigness', "hiphop street"),
 ("hat", r'us flag|donnie', "patriot"), ("hat", r'golf', "golf"), ("hat", r'silk', "luxe"), ("hat", r'dino|lips|always late|delights|heart', "cute"), ("hat", r'ranch|genuine', "western"), ("hat", r'narcos headband', "gym eighties"), ("hat", r'phil|quickscope|scorpio', "guns"),
 ("glasses", r'aviator|navigator', "vintage biker"), ("glasses", r'aviator', "military eighties"), ("glasses", r'cat eye|butterfly', "glam luxe cute"), ("glasses", r'wrap|visor|sport', "gym racing y2k"), ("glasses", r'round|octagonal', "boho hiphop"), ("glasses", r'round', "vintage"), ("glasses", r'square|rectangle|browline', "casual luxe"), ("glasses", r'oval|slim metal|rimless|rectangle', "y2k street"),
 ("glasses", r'raver|neon|vr headset', "costume club loud"), ("glasses", r'vr headset', "costume"), ("glasses", r'hunting|shooting', "hunting guns"), ("glasses", r'fishing', "fishing"), ("glasses", r'xl', "glam luxe"), ("glasses", r'clear', "office"), ("glasses", r'flag', "patriot"), ("glasses", r'\bblack$|\bblack\b(?!.*(pink|orange|yellow|blue|purple|green))', "plain"),
 ("neck", r'cowrie|bead', "beach boho cute"), ("neck", r'choker', "y2k goth"), ("neck", r'fishbone|small pendant|double pendant|large opal', "goth"), ("neck", r'body chain|fishbone|double chain|paperclip', "glam club"), ("neck", r'cuban|curb|rope|sovereign|glove', "hiphop"), ("neck", r'fine|paperclip|double chain', "plain office casual"), ("neck", r'gold|platinum', "luxe"),
 ("bracelet", r'leather|cord|cowrie', "boho beach western"), ("bracelet", r'cuban|chain|cuff|charm|bangle', "glam luxe"), ("bracelet", r'cuban', "hiphop"), ("bracelet", r'skull', "goth biker punk"), ("bracelet", r'silicone', "gym rude"), ("bracelet", r'us flag', "patriot"),
 ("watch", r'crowex|b&g|novak|chronograph', "luxe formal office"), ("watch", r'crowex|octane', "hiphop"), ("watch", r'takio', "gym vintage skate"), ("watch", r'analog', "office casual preppy"), ("watch", r'bead|wood', "boho beach"), ("watch", r'bangle', "glam boho"), ("ring", r'', "hiphop luxe"), ("ears", r'hoop', "glam y2k"), ("ears", r'drop|stud', "luxe office formal"), ("ears", r'septum|bar\b|nose|medusa|tragus|beauty', "punk goth grunge"),
 ("phones", r'', "gym street"), ("mask", r'ski mask|bandana|face wrap|gaiter|respirator', "crime"), ("mask", r'hockey|creepy|old person|luchador|senator|caricature|diving', "costume crime"), ("mask", r'headscarf', "boho"), ("mask", r'gaiter', "hunting fishing"), ("mask", r'surgical', "costume"),
 ("bag", r'', "hiphop"), ("gloves", r'', "racing biker"), ("helmet", r'motorcycle|biker', "biker racing"), ("helmet", r'skate', "skate"), ("helmet", r'bicycle', "gym"), ("armor", r'', "military crime guns"), ("grill", r'', "hiphop"), ("grill", r'full', "loud"), ("grill", r'panels', "street"),
 # hair
 ("hair", r'beachy|surf|wavy|flowing|layered flow', "beach summer boho"), ("hair", r'surf|curtains|flowing|layered|ear tuck', "skate casual"), ("hair", r'tousled|textured|shoulder length|bob\b|lob\b|fringe', "casual cute"),
 ("hair", r'straight (classic|lob|bob|side part|quiff)|side part|swept back', "office casual preppy"), ("hair", r'sleek bun|low bun|updo|clasped bun|^bun|pinned bun', "formal office luxe"), ("hair", r'slick back', "formal luxe office"), ("hair", r'short slick back|long slick back', "club glam"),
 ("hair", r'long wavy|high-volume|voluminous|wavy side part|wavy high|flicked', "glam luxe club sexy"), ("hair", r'voluminous|curly (bob|lob)|flicked|curls', "eighties vintage"), ("hair", r'ponytail', "gym casual cute"), ("hair", r'high (top )?ponytail', "club glam sexy hiphop y2k"),
 ("hair", r'cornrow|box braid|dutch braid c', "hiphop gym street"), ("hair", r'long braided|goddess', "club glam"), ("hair", r'side braids|dutch braids|top braids|french braid', "boho western cute"), ("hair", r'twin bun', "y2k cute club"), ("hair", r'clip|\bpin\b|headband|hair tie|90s preppy', "cute y2k preppy"), ("hair", r'headband|hair tie', "boho vintage"),
 ("hair", r'bun|knot', "cozy casual"), ("hair", r'loose|stray|messy|bed head|shaggy', "cozy grunge casual"), ("hair", r'pixie', "office minimal punk".replace("minimal", "plain")), ("hair", r'undercut', "street punk club"), ("hair", r'mullet|skullet', "western biker grunge vintage punk eighties"), ("hair", r'shaggy|rock star|choppy', "grunge punk skate"),
 ("hair", r'mohawk', "punk goth"), ("hair", r'faux hawk', "punk street club"), ("hair", r'buzz cut', "street hiphop gym military"), ("hair", r'(web|flames|cobra|scorpion|shards|shooting|snakeskin|tiger|leopard|zebra|brain|graffiti|jackals|stars?|geo|mosaic|beams|rainbow|heart|scalp|dazzle|twinkle|design|line|shards|lines|stripes|zig ?zag|nove|spiral|dotted|rose|bars) ?(&|web)?.*(buzz cut|faux hawk)', "club punk loud"),
 ("hair", r'crew cut|induction|caesar|french crop|skin fade|high fade|^buzz cut|side swept|flat top$', "military work casual plain office"), ("hair", r'quiff|pompadour|flat top|side part|cecilia', "vintage preppy formal"), ("hair", r'long straight|long wavy ear', "biker western boho"), ("hair", r'spiky|spikes', "y2k punk skate"), ("hair", r'hearts?\b|kitsch|rose', "cute"), ("hair", r'fade|crop', "hiphop street"),
 ("haircolor", r'^(?!.*(pink|blue|green|lilac|magenta|orange|intense red|platinum|peach|bleach)).*', "plain casual"), ("haircolor", r'jet black|off black', "goth hiphop formal punk"), ("haircolor", r'platinum|bleach', "club glam y2k punk"), ("haircolor", r'balayage|highlights|golden|light blonde|pale|honey', "beach luxe summer glam"),
 ("haircolor", r'ash|mousy|dark brown|chestnut|^light brown|dark blonde', "office work formal military"), ("haircolor", r'copper|strawberry', "boho vintage western"), ("haircolor", r'red', "goth punk club"), ("haircolor", r'pink|rose|lilac|peach', "cute y2k club punk"), ("haircolor", r'pink|blue|green|lilac|magenta|orange|peach|intense red|platinum rose', "loud"), ("haircolor", r'blue|green|magenta|orange', "punk costume"), ("haircolor", r'ombr', "y2k hiphop"),
]]
UP = rx(r'bun|knot|high (top )?ponytail|updo|mohawk|faux hawk|flat top|quiff|pompadour|spik|voluminous|high-volume|headband|hair tie|clip|\bpin\b|top braids|tousled quiff')  # doesn't go under a hat
DYED = rx(r'bleached|blonde|platinum|lilac|ombr|\b(aqua|blue|green|red|pink|orange|yellow|white|rainbow|fluoro|neon)\b|^rose |^black |-black')      # has a color of its own

# colors, by the words the game uses; the first one found in the name is the main one
COLORS = "black white gray red orange yellow green blue navy teal purple pink brown beige gold silver".split()
NEON, PASTEL = 16, 17
COLORWORD = {}
for c, words in {
 "black":"black anthracite onyx obsidian overdye", "white":"white ivory cream off-white eggshell milk pearl oyster snow dirty", "gray":"gray grey charcoal slate steel pewter gunmetal titanium melange smoky storm ash grayscale monochrome",
 "red":"red burgundy scarlet cherry crimson cranberry ruby maroon oxblood marsala blood wine port cinnamon", "orange":"orange coral tangerine apricot peach terracotta rust russet amber ginger salmon copper papaya",
 "yellow":"yellow ocher honey mustard lemon", "green":"green olive moss sage khaki emerald lime chartreuse fern grass forest leafy earthy mint seafoam jungle", "blue":"blue indigo cornflower denim sapphire sky icy cobalt",
 "navy":"navy midnight", "teal":"teal aqua aquamarine turquoise cyan", "purple":"purple violet lilac lavender plum eggplant mauve grape", "pink":"pink fuchsia magenta rose raspberry strawberry blossom bubblegum",
 "brown":"brown chocolate chestnut walnut cocoa cedar tortoiseshell mink bronze brandy toffee leopard cheetah snakeskin tiger cow", "beige":"beige tan sand sandstone taupe camel ecru almond stone champagne straw natural nude cork raffia dusty", "gold":"gold golden brass", "silver":"silver platinum chrome"}.items():
    for w in words.split(): COLORWORD[w] = c
WASH = [(rx(r'sand wash|faded indigo|stonewash|bleach(ed)? wash|raw indigo|acid wash|slate blue'), "blue")]
def colors(name, var):
    out, low = [], var.lower()
    if "acid wash" in low and "green" in low: low = "green"
    for p, c in WASH:
        if p.search(low) and not re.search(r'(^|\b)(black|gray)', low): out.append(c)
    for w in re.findall(r"off-white|[a-zé]+", low):
        c = COLORWORD.get(w)
        if w == "dusty": continue
        if c and c not in out: out.append(c)
    if not out and "camo" in low: out.append("green")
    if not out:
        for w in re.findall(r"[a-zé-]+", name.lower()):
            c = COLORWORD.get(w)
            if c and w not in ("rose", "sand", "port") and c not in out: out.append(c)
    return out

HAIR = [("platinum", "silver white yellow"), ("bleach", "yellow white"), ("copper|strawberry|orange|peach", "orange"), ("red", "red"), ("pink|rose|magenta", "pink"), ("lilac", "purple"), ("blue", "blue"), ("green", "green"), ("black", "black"), ("blonde", "yellow gold"), ("brown", "brown"), ("chestnut", "brown"), ("ash", "gray"), ("silver", "silver gray")]
def hair_colors(name):  # "Dark Blonde-Brown Ombré": in the order they're said
    low, at = name.lower(), {}
    for p, cc in HAIR:
        m = re.search(p, low)
        for c in cc.split() if m else (): at.setdefault(c, m.start())
    if 'platinum rose' in low: at['pink'] = -1
    return sorted(at, key=at.get)

def tags(slot, name, var):
    t, s = set(), name + " | " + var
    for slots, p, tt in RULES:
        if (not slots and slot != "haircolor" or slot in slots) and p.search(s if slot != "hair" else name): t.update(tt)
    if slot in ("hair", "haircolor"): return t - {"denim", "vintage"} if slot == "hair" and "Mullet" not in name and "Curl" not in name else t
    if slot in ("top","sweat","hoodie") and re.search(r'graphic|logo|t-shirt \|', s, re.I) and "plain" not in t: t.add("print")
    if slot == "top" and not t: t.update(("casual", "print"))
    if slot == "bracelet" and "Beaded" in name: t.update(("boho", "beach"))
    if name.startswith("Vintage Alpha Gas"): t.update(("racing", "vintage", "work"))
    if name in ("Bigness Mask",): t.update(("street", "crime"))
    if "swim" in t and slot == "bra" and "gym" in t: t.discard("swim")
    return t

def joaat(s):
    h = 0
    for b in s.lower().encode(): h = (h + b) & 0xffffffff; h = (h + (h << 10)) & 0xffffffff; h ^= h >> 6
    h = (h + (h << 3)) & 0xffffffff; h ^= h >> 11; return (h + (h << 15)) & 0xffffffff

def load(path):
    src = open(path, encoding='utf-8').read()
    def block(n):
        s = src.index('static const %s[] = {' % n); return src[s:src.index('\n};', s)]
    cats = re.findall(r'\{"([^"]*)", (\d), "([^"]*)", "([^"]*)"\}', block('CatCategory kCats'))
    strs = [json.loads('"' + m + '"') for m in re.findall(r'^\s*"((?:[^"\\]|\\.)*)",', block('char* const kStr'), re.M)]
    out = []
    for m in re.finditer(r'\{0x([0-9A-F]{8})u, (\d+), (\d+), (\d+), (\d+), (\d+), (\d+)\}', block('CatItem kItems')):
        i, c, n, v, g, f, p = m.groups()
        out.append((i, cats[int(c)][0], strs[int(n)], strs[int(v)], int(g), int(f)))
    return out

def build(path):
    rows = []
    for i, cat, name, var, g, f in load(path):
        if not name or name.strip() == "Loose Fit" or "no name in the game" in var or cat in ("Other", "Lashes", "Body Hair", "Skin Details") or name == "Female": continue
        slot = CAT.get(cat, "other")
        if i == "EBBAC146": continue  # left out on purpose
        if slot == "phones" and "Jersey" in name: continue  # a shirt filed under headphones
        if cat == "Outfits & Uniforms": continue
        rows.append(dict(id=i, cat=cat, slot=slot, name=name, var=var, g=g, cut=(1 if f & 16 else 0) | (slot == "hair" and (2 if UP.search(name) else 0) | (4 if DYED.search(name) else 0)), tags=tags(slot, name, var), colors=hair_colors(name) if slot in ("hair", "haircolor") else colors(name, var)))
    return rows

if __name__ == '__main__':
    rows = build(sys.argv[1])
    esc = lambda s: s.replace('\\', '\\\\').replace('"', '\\"')
    low = {}
    with open(sys.argv[2], 'w', encoding='utf-8') as o:
        o.write("// GENERATED by tools/make_items.py. Names and ids are the game's, as SolaceVI lists them (NOTICE.txt).\n")
        o.write("enum Slot : uint8_t { %s, SLOTS };\n" % ", ".join("S_" + s for s in SLOTS))
        o.write("enum Tag : uint8_t { %s, TAGS };\n" % ", ".join("T_" + s for s in TAGS))
        o.write("enum Color : uint8_t { %s, COLORS, C_neon = COLORS, C_pastel };\n" % ", ".join("C_" + s for s in COLORS))
        o.write('static const char* const kSlotNames[] = {%s};\n' % ", ".join('"%s"' % s for s in SLOTS))
        o.write('static const char* const kTagNames[] = {%s};\n' % ", ".join('"%s"' % s for s in TAGS))
        o.write('static const char* const kColorNames[] = {%s, "neon", "pastel"};\n' % ", ".join('"%s"' % s for s in COLORS))
        o.write('static const uint32_t kPlaces[] = {%s};\n' % ", ".join('0x%08Xu' % (joaat(PART[s]) if PART[s] else 0) for s in SLOTS))
        o.write("struct Item { uint32_t id; Slot slot; uint8_t gender, cut; int8_t main; uint32_t colors; uint64_t tags; const char *name, *var, *list; };\n")
        o.write("static const Item kItems[] = {\n")
        for r in rows:
            m = 0
            for c in r['colors']: m |= 1 << COLORS.index(c)
            v = r['var'].lower()
            if re.search(r'neon|fluoro|bright|vibrant|hot pink|lime', v): m |= 1 << NEON
            if re.search(r'pastel|baby|pale|light (pink|blue|yellow|teal)|mint|lilac|lavender|powder|icy|soft|blossom', v): m |= 1 << PASTEL
            t = sum(1 << TAGS.index(x) for x in r['tags'])
            o.write('{0x%su,S_%s,%d,%d,%d,0x%Xu,0x%Xull,"%s","%s","%s"},\n' % (r['id'], r['slot'], r['g'], int(r['cut']), COLORS.index(r['colors'][0]) if r['colors'] else -1, m, t, esc(r['name']), esc(r['var']), esc(r['cat'])))
        o.write("};\n")
    n = collections.Counter(r['slot'] for r in rows if not r['tags'])
    print(len(rows), "pieces; without a tag:", dict(n)); print("no color:", collections.Counter(r['slot'] for r in rows if not r['colors'] and r['slot'] not in ('hair','haircolor','other')))
    print("no tag:", sorted({r['slot'] + ": " + r['name'] for r in rows if not r['tags'] and r['slot'] not in ('hair','haircolor','other')}))
    print("no color:", sorted({r['name'] + " | " + r['var'] for r in rows if not r['colors'] and r['slot'] not in ('hair','haircolor','other')}))
